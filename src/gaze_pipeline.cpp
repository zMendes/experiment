#include "gaze_pipeline.h"

GazePipeline::GazePipeline(std::unique_ptr<IEyeTracker> tracker,
                           std::unique_ptr<ParticleFilter> particleFilter)
    : tracker_(std::move(tracker)),
      particleFilter_(std::move(particleFilter))
{
}

void GazePipeline::start()
{
    if (tracker_) {
        tracker_->start();
    }
}

void GazePipeline::stop()
{
    if (tracker_) {
        tracker_->stop();
    }
}

void GazePipeline::update(double dt)
{
    if (!tracker_ || !particleFilter_)
        return;

    tracker_->update();

    const std::vector<EyeSample> samples = tracker_->getSamplesSinceLastUpdate();

    if (samples.empty()) {
        particleFilter_->predictOnly(static_cast<float>(dt));
        return;
    }

    // Keep it low-latency: use the latest sample only.
    const EyeSample& s = samples.back();
    particleFilter_->step(s.screenNorm, static_cast<float>(dt));

    lastGaze_ = s.screenNorm;
    hasLastGaze_ = true;
}

glm::vec2 GazePipeline::getLastGaze() const
{
    if (!hasLastGaze_ || !particleFilter_ || !particleFilter_->isInitialized()) {
        return {0.0f, 0.0f};
    }

    return particleFilter_->getFilteredGaze();
}

glm::vec2 GazePipeline::getPredictedGaze(double latencySeconds) const
{
    if (!particleFilter_)
        return {0.0f, 0.0f};

    return particleFilter_->getPredictedGaze(static_cast<float>(latencySeconds));
}