#ifdef __linux__
#include <getopt.h>
#endif
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <filesystem>

#include "fovdots_scene.h"
#include "utils.h"
#include "my_random.h"
#include "saccade_experiment.h"
#include "pilot_experiment.h"
#include "freestyle_experiment.h"
#include "tracking_error_experiment.h"
#include "foveaflex.h"
#include "my_random.h"

#ifdef USE_PUPIL
#include "pupil.h"
#endif
#ifdef USE_BEAM
#include "beam.h"
#endif
#ifdef USE_TOBII
#include "tobii.h"
#endif
#ifdef USE_GAZEPOINT
#include "gazepoint.h"
#endif

FovdotsScene::FovdotsScene(int argc, char **argv, std::string texture_path, bool isMultipleTextures)
    : m_argc(argc),
      m_argv(argv),
      m_texture_path(texture_path),
      m_isMultipleTextures(isMultipleTextures),
      m_camera(glm::vec3(-180.744f, 172.131f, -10.54f),
               glm::vec3(0.0f, 1.0f, 0.0f),
               0.89f,
               -17.04f)
{
    if (argc >= 2 && std::string(argv[1]) == "--replay")
    {
        if (argc < 4)
            throw std::runtime_error("Usage: experiment --replay <session_dir> <output_dir> [trial] [--textures path] [--texture-offset N] [--hide-target]");
        m_replay = true;
        m_replaySession = argv[2];
        m_replayOutput = argv[3];
        bool haveTrial=false;
        for (int arg=4; arg<argc; ++arg) {
            const std::string option=argv[arg];
            if (option=="--textures" && arg+1<argc) m_texture_path=argv[++arg];
            else if (option=="--texture-offset" && arg+1<argc) {
                const std::string value=argv[++arg]; size_t used=0;
                if (value.empty() || value[0]=='-') throw std::runtime_error("Texture offset must be non-negative");
                m_legacyTextureOffset=std::stoull(value,&used);
                if (used!=value.size()) throw std::runtime_error("Invalid texture offset");
            } else if (option=="--hide-target") m_legacyHideTarget=true;
            else if (!haveTrial && !option.empty() && option[0]!='-') {
                size_t used=0; m_replayTrial=std::stoi(option,&used); haveTrial=true;
                if (used!=option.size() || m_replayTrial<0) throw std::runtime_error("Invalid trial ID");
            } else throw std::runtime_error("Unknown replay argument: " + option);
        }
        namespace fs=std::filesystem;
        const auto recordedStates=fs::path(m_replaySession)/"render_state.csv";
        m_replayLegacy=!fs::exists(recordedStates);
        if (fs::exists(m_replayOutput)) throw std::runtime_error("Replay output already exists; use a new directory");
        fs::create_directories(m_replayOutput);
        m_target = new Target(13.0f);
        if (m_replayLegacy) LoadLegacyReplay();
        else {
            m_replayRows=replay::read(recordedStates);
            replay::validate(m_replayRows);
            const auto manifest=replay::read(fs::path(m_replaySession)/"textures.csv");
            for (const auto& asset:manifest) {
                const auto file=fs::path(m_texture_path)/asset.at("filename");
                if (replay::fingerprint(file)!=asset.at("fnv1a64")) throw std::runtime_error("Texture changed: " + file.string());
                m_textureFiles.push_back(file.string()); m_textures.push_back(loadTexture(file.string().c_str()));
            }
            fs::copy_file(recordedStates,fs::path(m_replayOutput)/"render_state.csv");
        }
        if (m_textures.empty()) throw std::runtime_error("No replay textures");
        const auto& r=m_replayRows.front();
        if (replay::get(r,"width")!=SCR_WIDTH || replay::get(r,"height")!=SCR_HEIGHT)
            throw std::runtime_error("Replay screen size must match SCR_WIDTH/HEIGHT");
        m_contentWidth=static_cast<int>(replay::get(r,"content_width"));
        m_contentHeight=static_cast<int>(replay::get(r,"content_height"));
        CONTENT_WIDTH=m_contentWidth; CONTENT_HEIGHT=m_contentHeight;
        m_currentTexture=m_textures.front();
        m_experiment=new ReplayExperiment();
        m_experimentType=ExperimentType::Saccade;
        m_exportIndex.open(fs::path(m_replayOutput)/"frames.csv");
        if (!m_exportIndex) throw std::runtime_error("Cannot create export index");
        for (const char* name:{"raw_gaze.csv","gaze_samples.csv","results.csv","frame_log.csv","frame_log_pilot.csv","replay_info.txt","trial_events.csv","textures.csv"}) {
            const auto source=fs::path(m_replaySession)/name;
            if (fs::exists(source)) fs::copy_file(source,fs::path(m_replayOutput)/name);
        }
        return;
    }
    MyRandom::Init();

    int n_subject = -1;
    if (argc == 1)
    {
        std::cerr << "Usage: " << argv[0] << "<pilot|main|freestyle> <subject_number>" << std::endl;
        throw std::runtime_error("Missing experiment arguments");
    }
    if (argc == 2)
    {
        main_experimentType = ExperimentType::Freestyle;
        n_subject = std::stoi(argv[1]);
    }
    if (argc == 3)
    {
        std::string experimentTypeStr = argv[1];
        if (experimentTypeStr == "pilot")
            main_experimentType = ExperimentType::Pilot;
        else if (experimentTypeStr == "main")
            main_experimentType = ExperimentType::Saccade;
        else if (experimentTypeStr == "freestyle")
            main_experimentType = ExperimentType::Freestyle;
        else
        {
            throw std::runtime_error("Invalid experiment type: " + experimentTypeStr);
        }
        n_subject = std::stoi(argv[2]);
    }
    if (argc > 3)
        throw std::runtime_error("Unexpected arguments");
    if (!createSubjectFolder(n_subject))
    {
        throw std::runtime_error("Failed to create subject folder");
    }
    subjectPath = "results/subject_" + std::to_string(n_subject);

    // Experiment trial data
    m_target = new Target(13.0f);

    // fovdots texture
    //  Load texture from m_texture_path
    if (m_isMultipleTextures)
    {
        // load each texture in m_texture_path folder
        // Preserve the existing sequence order; record it so replay never relies on directory iteration.
        std::vector<std::string> texture_files = getTexturesInDirectory(m_texture_path);
        m_textureFiles = texture_files;
        if (texture_files.empty())
            throw std::runtime_error("No texture files");
        for (const auto &file : texture_files)
        {
            m_textures.push_back(loadTexture(file.c_str()));
        }
        m_currentTextureIndex = 0;
        m_currentTexture = m_textures[m_currentTextureIndex];
    }
    else
    {
        m_textureFiles = {m_texture_path};
        m_fovdots_texture = loadTexture(m_texture_path.c_str());
        m_currentTexture = m_fovdots_texture;
    }

    glBindTexture(GL_TEXTURE_2D, m_currentTexture);
    int textureWidth, textureHeight;
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &textureWidth);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &textureHeight);
    m_contentWidth = std::min(textureWidth, (int)SCR_WIDTH);
    m_contentHeight = std::min(textureHeight, (int)SCR_HEIGHT);
    CONTENT_HEIGHT = m_contentHeight;
    CONTENT_WIDTH = m_contentWidth;

    float cropPixelsY = (textureHeight - m_contentHeight) * 0.5f;
    cropMinY = cropPixelsY / static_cast<float>(textureHeight);
    cropMaxY = (textureHeight - cropPixelsY) / static_cast<float>(textureHeight);

    float cropPixelsX = (textureWidth - m_contentWidth) * 0.5f;
    cropMinX = cropPixelsX / static_cast<float>(textureWidth);
    cropMaxX = (textureWidth - cropPixelsX) / static_cast<float>(textureWidth);

    WriteAssetManifest();
    m_renderLog.open(subjectPath + "/render_state.csv");
    if (!m_renderLog)
        throw std::runtime_error("Cannot create render_state.csv");

    m_trialEvents.open(subjectPath + "/trial_events.csv");
    if (!m_trialEvents)
        throw std::runtime_error("Cannot create trial_events.csv");
    m_trialEvents << "timestamp,trial,event,selected_interval\n";
    m_trialEvents << std::setprecision(17);
    tracker = createTracker();
    gazePipeline = std::make_unique<GazePipeline>(tracker.get(), false);
    if (gazePipeline->start())
        m_experimentType = ExperimentType::TrackingError;
    else
        m_experimentType = main_experimentType; // ExperimentType::Freestyle;

    raw_gaze_log = std::vector<EyeSample>();
    frame_logs = std::vector<FrameLog>();
    if (m_experimentType == ExperimentType::Pilot)
        m_experiment = new Pilot(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
    if (m_experimentType == ExperimentType::Saccade)
        m_experiment = new SaccadeExperiment(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
    if (m_experimentType == ExperimentType::TrackingError)
        m_experiment = new TrackingErrorExperiment(gazePipeline.get(), raw_gaze_log, m_target, subjectPath);
    if (m_experimentType == ExperimentType::Freestyle)
        m_experiment = new FreestyleExperiment(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
}

void FovdotsScene::OnInit(SceneContext &ctx)
{
    m_ctx = ctx;
    glfwSetInputMode(m_ctx.window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
    glfwGetFramebufferSize(m_ctx.window, &m_screenWidth, &m_screenHeight);
    glfwSetWindowUserPointer(m_ctx.window, this);
    glfwSetCursorPosCallback(m_ctx.window,
                             [](GLFWwindow *window, double xpos, double ypos)
                             {
                                 auto *scene =
                                     static_cast<FovdotsScene *>(glfwGetWindowUserPointer(window));

                                 if (scene)
                                     scene->mouse_callback(window, xpos, ypos);
                             });
    glfwSetKeyCallback(m_ctx.window,
                       [](GLFWwindow *window, int key, int scancode, int action, int mods)
                       {
                           auto *scene =
                               static_cast<FovdotsScene *>(glfwGetWindowUserPointer(window));

                           if (scene)
                               scene->key_callback(window, key, scancode, action, mods);
                       });
    glfwSetFramebufferSizeCallback(m_ctx.window,
                                   [](GLFWwindow *window, int width, int height)
                                   {
                                       auto *scene =
                                           static_cast<FovdotsScene *>(glfwGetWindowUserPointer(window));

                                       if (scene)
                                           scene->framebuffer_size_callback(window, width, height);
                                   });

    glDisable(GL_DEPTH_TEST);

    const auto shaderRoot = (m_replay && !m_replayLegacy) ? std::filesystem::path(m_replaySession) / "shaders" : std::filesystem::path("shaders");
    auto shaderPath = [&](const char *name)
    { return (shaderRoot / name).string(); };
    m_shader = new Shader(shaderPath("fovdots.vs").c_str(), shaderPath("fovdots.fs").c_str());
    m_cross_shader = new Shader(shaderPath("cross.vs").c_str(), shaderPath("cross.fs").c_str());
    m_screenShader = new Shader(shaderPath("screen.vs").c_str(), shaderPath("screen.fs").c_str());
    m_compositeShader = new Shader(shaderPath("composite.vs").c_str(), shaderPath("composite.fs").c_str());
    m_gaze = new Shader(shaderPath("gaze.vs").c_str(), shaderPath("gaze.fs").c_str());

    initQuad(&m_contentVAO);

    fovQualityLow = m_replay ? static_cast<unsigned int>(replay::get(m_replayRows.front(), "quality_low")) : FOV_LOW_QUALITY;
    fovQualityMedium = m_replay ? static_cast<unsigned int>(replay::get(m_replayRows.front(), "quality_medium")) : FOV_MEDIUM_QUALITY;
    InitFramebuffers();

    if (m_replay)
    {
        if (m_screenWidth != static_cast<int>(SCR_WIDTH) || m_screenHeight != static_cast<int>(SCR_HEIGHT))
            throw std::runtime_error("Replay framebuffer has wrong dimensions (check display scaling)");
        glfwSwapInterval(0);
        return; // no tracker, font, debug window, or interactive trial state in offline replay
    }
    text = new Text();
    text->Init(FONT_PATH, "shaders/text.vs", "shaders/text.fs", 48);

    m_debugMonitor = new DebugMonitor();
    m_debugMonitor->Init(m_ctx.window);
}

void FovdotsScene::OnUpdate(float dt)
{
    if (m_replay)
    {
        ApplyReplayState();
        return;
    }
    ++m_frameId;
    m_updateTime = glfwGetTime();
    if (m_isMultipleTextures)
    {
        m_currentTextureIndex = (m_currentTextureIndex + 1) % m_textures.size();
        m_currentTexture = m_textures[m_currentTextureIndex];
    }
    else
    {
        m_currentTexture = m_fovdots_texture;
    }
    m_experiment->Update(dt);
    if (m_experiment->IsCompleted())
    {
        experimentCount++;
        if (experimentCount == 1)
        {
            switch (main_experimentType)
            {
            case ExperimentType::Pilot:
                m_experiment = new Pilot(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
                m_experimentType = ExperimentType::Pilot;
                break;
            case ExperimentType::Saccade:
                m_experiment = new SaccadeExperiment(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
                m_experimentType = ExperimentType::Saccade;
                break;
            case ExperimentType::Freestyle:
                m_experiment = new FreestyleExperiment(gazePipeline.get(), raw_gaze_log, frame_logs, m_target, subjectPath);
                m_experimentType = ExperimentType::Freestyle;
                break;
            default:
                std::cerr << "Invalid experiment type: " << static_cast<int>(main_experimentType) << std::endl;
                break;
            }
        }
        else if (experimentCount == 2)
        {
            m_experiment = new TrackingErrorExperiment(gazePipeline.get(), raw_gaze_log, m_target, subjectPath, false);
            m_experimentType = ExperimentType::TrackingError;
        }
        else
        {
            gazePipeline->stop();
            std::cout << "Experiment completed. Exiting..." << std::endl;
            glfwSetWindowShouldClose(m_ctx.window, true);
        }
    }
}

void FovdotsScene::OnRender()
{
    if (m_replay)
    {
        if (m_replayReady)
            ExportReplayFrame();
        return;
    }
    // if m_experiment is a SaccadeExperiment instance, call OnRenderSaccadeExperiment
    if (m_experimentType == ExperimentType::Saccade || m_experimentType == ExperimentType::Freestyle || m_experimentType == ExperimentType::Pilot)
        OnRenderSaccadeExperiment();
    else if (m_experimentType == ExperimentType::TrackingError)
        OnRenderTrackingErrorExperiment();
    if (m_experimentType == ExperimentType::Pilot || m_experimentType == ExperimentType::Saccade)
        CaptureRenderState();
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR)
        std::cout << err << std::endl;
}

void FovdotsScene::OnRenderSaccadeExperiment()
{
    glm::vec2 gaze;
    glm::vec2 currentRadius = m_experiment->getCurrentRadius() * glm::vec2(m_screenWidth, m_screenHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, m_screenWidth, m_screenHeight);

    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_experiment->ShouldDrawScene() && currentRadius != glm::vec2(0.0f, 0.0f))
    {
        // HIGH RES PASS
        gaze = m_experiment->getTrueGazePosition();
        glm::vec2 gazePx = gaze * glm::vec2(m_screenWidth, m_screenHeight);

        glm::vec2 viewportOrigin(
            (m_screenWidth - m_contentWidth) * 0.5f,
            (m_screenHeight - m_contentHeight) * 0.5f);

        glm::vec2 gazeInContentPx = gazePx - viewportOrigin;
        glBindFramebuffer(GL_FRAMEBUFFER, m_fboHigh);
        glViewport(0, 0, m_contentWidth, m_contentHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        m_shader->use();
        glBindVertexArray(m_contentVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_currentTexture);
        m_shader->setInt("contentTexture", 0);
        m_shader->setVec2("cropX", glm::vec2(cropMinX, cropMaxX));
        m_shader->setVec2("cropY", glm::vec2(cropMinY, cropMaxY));
        glEnable(GL_SCISSOR_TEST);
        glScissor((int)(gazeInContentPx.x - currentRadius.x), (int)(gazeInContentPx.y - currentRadius.y), 2 * currentRadius.x, 2 * currentRadius.y);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisable(GL_SCISSOR_TEST);

        // MEDIUM RES PASS
        glBindFramebuffer(GL_FRAMEBUFFER, m_fboMedium);
        glViewport(0, 0, m_contentWidth / fovQualityMedium, m_contentHeight / fovQualityMedium);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glBindVertexArray(m_contentVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_currentTexture);
        m_shader->setInt("contentTexture", 0);
        m_shader->setVec2("cropX", glm::vec2(cropMinX, cropMaxX));
        m_shader->setVec2("cropY", glm::vec2(cropMinY, cropMaxY));
        glEnable(GL_SCISSOR_TEST);
        int mediumW = m_contentWidth / fovQualityMedium;
        int mediumH = m_contentHeight / fovQualityMedium;

        int centerX = (int)(gazeInContentPx.x * mediumW / m_contentWidth);
        int centerY = (int)(gazeInContentPx.y * mediumH / m_contentHeight);

        int rx = 2 * (int)(currentRadius.x / fovQualityMedium);
        int ry = 2 * (int)(currentRadius.y / fovQualityMedium);

        glScissor(centerX - rx, centerY - ry, 2 * rx, 2 * ry);

        glScissor(centerX - rx, centerY - ry, 2 * rx, 2 * ry);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisable(GL_SCISSOR_TEST);

        // LOW RES PASS
        glBindFramebuffer(GL_FRAMEBUFFER, m_fboLow);
        glViewport(0, 0, m_contentWidth / fovQualityLow, m_contentHeight / fovQualityLow);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glBindVertexArray(m_contentVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_currentTexture);
        m_shader->setInt("contentTexture", 0);
        m_shader->setVec2("cropX", glm::vec2(cropMinX, cropMaxX));
        m_shader->setVec2("cropY", glm::vec2(cropMinY, cropMaxY));
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // MERGE PASS
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDisable(GL_DEPTH_TEST);
        glViewport(m_screenWidth / 2 - m_contentWidth / 2, m_screenHeight / 2 - m_contentHeight / 2, m_contentWidth, m_contentHeight);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        m_compositeShader->use();
        m_compositeShader->setInt("highTexture", 0);
        m_compositeShader->setInt("mediumTexture", 1);
        m_compositeShader->setInt("lowTexture", 2);
        m_compositeShader->setVec2("gaze", gazeInContentPx / glm::vec2(m_contentWidth, m_contentHeight));
        m_compositeShader->setVec2("radius", currentRadius / glm::vec2(m_contentWidth, m_contentHeight));
        m_compositeShader->setBool("showShading", m_showShading);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_textureHigh);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, m_textureMedium);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, m_textureLow);

        glBindVertexArray(m_contentVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        m_cross_shader->use();
        m_target->draw(*m_cross_shader);
    }
    else if (m_experiment->ShouldDrawScene())
    {
        m_screenShader->use();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        glViewport(m_screenWidth / 2 - m_contentWidth / 2, m_screenHeight / 2 - m_contentHeight / 2, m_contentWidth, m_contentHeight);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_currentTexture);
        m_screenShader->setInt("contentTexture", 0);
        m_screenShader->setVec2("cropX", glm::vec2(cropMinX, cropMaxX));
        m_screenShader->setVec2("cropY", glm::vec2(cropMinY, cropMaxY));
        m_screenShader->setBool("showShading", m_showShading);
        glBindVertexArray(m_contentVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        m_cross_shader->use();
        m_target->draw(*m_cross_shader);
    }

    if (m_experiment->IsResponse())
    {
        m_screenShader->use();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDisable(GL_DEPTH_TEST);
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        m_screenShader->setBool("showShading", m_showShading);
        std::string prompt = "Qual clipe apresenta foveacao?\n(1) Clipe 1\n(2) Clipe 2";
        text->Render(prompt, 50.0f, m_screenHeight - 100.0f, 1.0f, glm::vec3(0.8f, 0.8f, 0.8f), m_screenWidth, m_screenHeight);

        std::string count = std::to_string(m_experiment->GetCurrentTrial() + 1) + "/" + std::to_string(m_experiment->GetTotalTrials());
        text->Render(count, 50.0f, 100.0f, 1.0f, glm::vec3(0.8f, 0.8f, 0.8f), m_screenWidth, m_screenHeight);
    }
    if (m_experiment->IsStart())
    {
        m_screenShader->use();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDisable(GL_DEPTH_TEST);
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        m_screenShader->setBool("showShading", m_showShading);
        std::string prompt = "Pressione a tecla ESPACO para iniciar o proximo clipe.";
        text->Render(prompt, 50.0f, 200.0f, 1.0f, glm::vec3(0.8f, 0.8f, 0.8f), m_screenWidth, m_screenHeight);
        std::string count = std::to_string(m_experiment->GetCurrentTrial() + 1) + "/" + std::to_string(m_experiment->GetTotalTrials());
        text->Render(count, 50.0f, 100.0f, 1.0f, glm::vec3(0.8f, 0.8f, 0.8f), m_screenWidth, m_screenHeight);
    }
}

void FovdotsScene::OnRenderTrackingErrorExperiment()
{
    auto *trackerErrorExperiment = dynamic_cast<TrackingErrorExperiment *>(m_experiment);
    if (!trackerErrorExperiment)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, m_screenWidth, m_screenHeight);
    glDisable(GL_DEPTH_TEST);

    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_gaze->use();
    glm::vec2 gaze = trackerErrorExperiment->getTrueGazePosition() * glm::vec2(m_screenWidth, m_screenHeight);
    m_gaze->setVec2("gaze", gaze);
    m_gaze->setFloat("radius", angleToPixels(0.1f));
    m_gaze->setVec4("color", glm::vec4(0.0, 0.0, 1.0, 0.2));
    glBindVertexArray(m_contentVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    m_target->draw(*m_cross_shader);

    if (trackerErrorExperiment->IsResponse())
    {
        std::string prompt;
        float yPos = 140.0f;
        if (trackerErrorExperiment->ShouldTextGoUp())
            yPos = m_screenHeight - 140.0f;
        if (trackerErrorExperiment->ShouldTryAgain())
            prompt = "O erro de rastreamento foi muito grande. \nTente novamente.";
        else
            prompt = "Pressione a tecla ESPACO enquanto estiver olhando para o alvo \npara prosseguir.";
        text->Render(prompt, 20.0f, yPos, 1.0f,
                     glm::vec3(0.8f, 0.8f, 0.8f), m_screenWidth, m_screenHeight);
    }
}
void FovdotsScene::OnShutdown()
{
    if (gazePipeline)
        gazePipeline->stop();
    m_trialEvents.flush();
    m_trialEvents.close();
    m_renderLog.flush();
    m_renderLog.close();
    m_exportIndex.flush();
    m_exportIndex.close();
    delete m_shader;
    delete m_screenShader;
    delete m_predictor;
    delete m_target;
    delete m_experiment;
}

void FovdotsScene::InitFramebuffers()
{
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_screenWidth, m_screenHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);

    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_screenWidth, m_screenHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    createFramebuffers(m_fboHigh, m_textureHigh, m_rboHigh, m_contentWidth, m_contentHeight);
    createFramebuffers(m_fboMedium, m_textureMedium, m_rboMedium, m_contentWidth / fovQualityMedium, m_contentHeight / fovQualityMedium);
    createFramebuffers(m_fboLow, m_textureLow, m_rboLow, m_contentWidth / fovQualityLow, m_contentHeight / fovQualityLow);
}

void FovdotsScene::key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_ESCAPE)
    {
        glfwSetWindowShouldClose(window, true);
        return;
    }
    if (m_replay)
        return;
    if (m_experiment->IsStart() && key == GLFW_KEY_SPACE)
    {
        m_trialEvents << glfwGetTime() << ',' << m_experiment->GetCurrentTrial() << ",start,0\n";
        m_experiment->NextTrial(0);
        return;
    }

    if ((key == GLFW_KEY_1 || key == GLFW_KEY_KP_1) && m_experiment->IsResponse())
    {
        m_trialEvents << glfwGetTime() << ',' << m_experiment->GetCurrentTrial() << ",response,1\n";
        m_experiment->NextTrial(1);
    }
    else if ((key == GLFW_KEY_2 || key == GLFW_KEY_KP_2) && m_experiment->IsResponse())
    {
        m_trialEvents << glfwGetTime() << ',' << m_experiment->GetCurrentTrial() << ",response,2\n";
        m_experiment->NextTrial(2);
    }

    if (key == GLFW_KEY_C)
        m_showShading = !m_showShading;
}
void FovdotsScene::mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    m_posX = (float)xpos / m_screenWidth;
    m_posY = 1.0f - (float)ypos / m_screenHeight;
}

void FovdotsScene::framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    m_screenWidth = width;
    m_screenHeight = height;
    glViewport(0, 0, width, height);
}

std::unique_ptr<IEyeTracker> FovdotsScene::createTracker()
{
#ifdef USE_GAZEPOINT
    std::cout << "Using Gazepoint eye tracker." << std::endl;
    return std::make_unique<Gazepoint>(subjectPath);
#else
    std::cout << "No eye tracker defined. Running without eye tracking." << std::endl;
    return nullptr;
#endif
}

DebugState FovdotsScene::GetDebugState() const
{
    DebugState state;

    if (!gazePipeline || !m_target || !m_experiment)
        return state;

    state.rawGaze = gazePipeline->getCurrentRawGaze();
    state.filteredGaze = gazePipeline->getCurrentFilteredGaze();
    state.trueGaze = m_experiment->getTrueGazePosition();

    state.target = m_target->getPositionNormalized();
    state.radius = m_experiment->getCurrentRadius();
    state.radiusDva = normRadiusToAngle(state.radius);

    const glm::vec2 targetDva = normToAngle(state.target);
    state.rawTargetErrorDva = glm::length(normToAngle(state.rawGaze) - targetDva);
    state.filteredTargetErrorDva = glm::length(normToAngle(state.filteredGaze) - targetDva);

    state.currentTrial = m_experiment->GetCurrentTrial();
    state.totalTrials = m_experiment->GetTotalTrials();

    state.isStart = m_experiment->IsStart();
    state.isResponse = m_experiment->IsResponse();
    state.shouldDrawScene = m_experiment->ShouldDrawScene();

    state.phase = m_experiment->getPhase();

    return state;
}

bool FovdotsScene::createSubjectFolder(int &subjectNumber)
{
    if (subjectNumber < 0)
    {
        // If subject number is not provided, generate a random one
        subjectNumber = MyRandom::Int(0, 9999);
        while (std::filesystem::exists("results/subject_" + std::to_string(subjectNumber)))
        {
            subjectNumber = MyRandom::Int(0, 9999);
        }
    }
    std::string baseDir = "results";
    baseDir += "/subject_" + std::to_string(subjectNumber);
    if (std::filesystem::exists(baseDir))
    {
        std::cerr << "Subject data already exists: " << baseDir << std::endl;
        return false;
    }
    std::filesystem::create_directories(baseDir);
    std::cout << "Created directory: " << baseDir << std::endl;
    return true;
}