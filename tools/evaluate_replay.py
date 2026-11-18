"""Resample recorded application-frame timing onto a constant-FPS timeline; optionally score it.
No playback or export wall clock is used. Requires numpy and Pillow; --score also needs pyfvvdp.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import numpy as np
from legacy_replay import read_csv, write_csv


def load_gaze(root, explicit=None):
    """Accept both old valid-sample-only raw_gaze.csv and newer gaze_samples.csv."""
    root=Path(root)
    if explicit is not None:
        path=Path(explicit)
        if not path.exists(): raise FileNotFoundError(path)
    else:
        path=next((root/name for name in ('gaze_samples.csv','raw_gaze.csv') if (root/name).exists()),None)
    if path is None: return None, 'frame_log_gaze_sample_time_unknown'
    rows=read_csv(path)
    if not rows: return [], 'empty_gaze_file'
    if 'synchronized_time' in rows[0]:
        if any(not r.get('synchronized_time') for r in rows):
            raise ValueError('Gaze file has no clock alignment')
        kind='tracker_synchronized_time'
    elif all(k in rows[0] for k in ('timestamp','norm_x','norm_y')):
        # Original Gazepoint raw_gaze.csv already uses the application's clock and y-up coordinates.
        # It retained only valid samples; absence of an invalid row is NOT evidence of valid gaze.
        rows=[dict(synchronized_time=r['timestamp'],norm_x=r['norm_x'],norm_y=r['norm_y'],valid=1) for r in rows]
        kind='legacy_valid_samples_only'
    else: raise ValueError('Unrecognized gaze CSV; expected raw_gaze.csv or gaze_samples.csv')
    for r in rows: r['gaze_source']=kind
    return rows, kind


def timeline(rows, fps, max_gaze_age=0.100, samples=None):
    if not np.isfinite(fps) or fps <= 0:
        raise ValueError('FPS must be positive')
    ts = np.array([float(r['swap_return_time']) for r in rows])
    ends = np.array([float(r['state_end_time']) for r in rows])
    if len(rows)==0 or np.any(np.diff(ts)<=0) or np.any(ends<=ts):
        raise ValueError('Missing or non-increasing frame timestamps')
    if len(rows)>1 and not np.allclose(ends[:-1],ts[1:],rtol=0,atol=1e-8):
        raise ValueError('Missing source frames within this clip; refusing to bridge a gap')
    # Sample-and-hold: never interpolate rendered radii/targets or invent intermediate images.
    duration=ends[-1]-ts[0]
    n=int(math.ceil(duration*fps-1e-9))
    times=ts[0]+np.arange(n)/fps
    indices=np.searchsorted(ts,times,side='right')-1
    sample_times=None
    if samples is not None:
        sample_times=np.array([float(s['synchronized_time']) for s in samples])
        if np.any(np.diff(sample_times)<0): raise ValueError('Gaze timestamps must be sorted')
    output=[]
    for k,(t,j) in enumerate(zip(times,indices)):
        r=rows[int(j)]; w,h=int(float(r['width'])),int(float(r['height']))
        gx,gy=float(r['raw_gaze_x']),float(r['raw_gaze_y'])
        st=float(r['gaze_sample_time'])
        valid=float(r['gaze_sample_sequence'])>0
        source='last_sample_consumed_by_renderer'
        if sample_times is not None:
            si=int(np.searchsorted(sample_times,t,side='right')-1)
            if si>=0:
                sample=samples[si]
                gx,gy=float(sample['norm_x']),float(sample['norm_y'])
                st=sample_times[si]; valid=int(sample['valid'])!=0
            else:
                valid=False; st=-1
            source=samples[si].get('gaze_source','tracker_synchronized_time') if si>=0 else 'no_preceding_gaze_sample'
        age=t-st if st>=0 else float('inf')
        # GL normalized screen positions are continuous coordinates measured from the bottom-left.
        # FovVideoVDP uses top-left pixel indices, with pixel centers at index + 0.5 internally.
        x,y=gx*w-.5,(1-gy)*h-.5
        finite=math.isfinite(x) and math.isfinite(y)
        valid=valid and finite and -.5<=x<=w-.5 and -.5<=y<=h-.5 and 0<=age<=max_gaze_age
        output.append(dict(output_frame=k,clip_time=k/fps,source_time=t,source_frame_id=r['frame_id'],
                           test_path=r['test_path'],reference_path=r['reference_path'],
                           gaze_x_px=x,gaze_y_px=y,gaze_valid=int(valid),gaze_age_s=age,gaze_source=source,
                           render_center_x_norm=r['render_gaze_x'],render_center_y_norm=r['render_gaze_y'],
                           radius_x_norm=r['radius_x'],radius_y_norm=r['radius_y']))
    return output, duration


def score_frames(root, rows, frame_timeline, fps, display, diagonal, distance):
    import torch
    import pyfvvdp
    from PIL import Image
    from pyfvvdp.video_source import fvvdp_video_source_dm
    from pyfvvdp.fvvdp_display_model import fvvdp_display_geometry

    w,h=int(float(rows[0]['width'])),int(float(rows[0]['height']))
    geometry=fvvdp_display_geometry((w,h),distance_m=distance,diagonal_size_inches=diagonal)
    fv=pyfvvdp.fvvdp(display_name=display,display_geometry=geometry,foveated=True,heatmap=None)
    class Frames(fvvdp_video_source_dm):
        def __init__(self):
            super().__init__(display_photometry=fv.display_photometry,color_space_name=fv.color_space)
            self.cache={}
        def get_video_size(self): return (h,w,len(frame_timeline))
        def get_frames_per_second(self): return fps
        def get_test_frame(self,frame,device): return self.load('test_path',frame,device)
        def get_reference_frame(self,frame,device): return self.load('reference_path',frame,device)
        def load(self,kind,frame,device):
            path=root/frame_timeline[frame][kind]
            key=(str(path),str(device))
            if kind in self.cache and self.cache[kind][0]==key: return self.cache[kind][1]
            with Image.open(path) as image:
                if image.size!=(w,h): raise ValueError(f'Wrong frame dimensions: {path}')
                rgb=np.array(image.convert('RGB'))
            encoded=torch.from_numpy(rgb).permute(2,0,1)[None,:,None].to(device,dtype=torch.float32)/255.0
            linear=self.dm_photometry.forward(encoded)
            luminance=sum(linear[:,c:c+1]*self.color_to_luminance[c] for c in range(3))
            self.cache[kind]=(key,luminance)
            return luminance
    gaze=np.array([[r['gaze_x_px'],r['gaze_y_px']] for r in frame_timeline],dtype=np.float32)
    with torch.no_grad():
        quality,_=fv.predict_video_source(Frames(),fixation_point=gaze)
    q=quality.item()
    return dict(jod=q,p_reference_better=.5*(1+math.erf((10-q)/(1.4826*math.sqrt(2)))),
                metric_info=fv.get_info_string())


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('export_directory',type=Path)
    p.add_argument('--fps',type=float,required=True,help='Playback/analysis FPS, not export speed. Resampling application timestamps is still an approximation to physical scanout.')
    p.add_argument('--trial',type=int)
    p.add_argument('--clip',type=int,choices=[1,2])
    p.add_argument('--max-gaze-age',type=float,default=.100)
    p.add_argument('--gaze-file',type=Path,help='Existing raw_gaze.csv or gaze_samples.csv; auto-detected in export folder')
    p.add_argument('--allow-held-gaze',action='store_true',help='Explicit sensitivity analysis only: score even when gaze age/validity is not verified; never silently exclude image frames.')
    p.add_argument('--score',action='store_true')
    p.add_argument('--display',default='standard_fhd',help='Photometry preset; replace with measured photometry for calibrated comparisons')
    p.add_argument('--diagonal-inches',type=float,default=22,help='Default comes from the supplied constants.cpp; verify actual display')
    p.add_argument('--distance-m',type=float,default=.600,help='Default comes from the supplied constants.cpp; verify actual distance')
    a=p.parse_args()
    import os
    a.export_directory = Path.cwd() / a.export_directory

    rows=read_csv(a.export_directory/'frames.csv')

    samples,gaze_kind=load_gaze(a.export_directory,a.gaze_file)
    groups={}
    for r in rows:
        key=(int(float(r['trial'])),int(float(r['clip'])))
        if a.trial is not None and key[0]!=a.trial: continue
        if a.clip is not None and key[1]!=a.clip: continue
        groups.setdefault(key,[]).append(r)
    if not groups: raise ValueError('No matching exported clips')
    results=[]
    for (trial,clip),group in groups.items():
        sampled,duration=timeline(group,a.fps,a.max_gaze_age,samples)
        name=f'trial_{trial}_clip_{clip}_{a.fps:g}fps'
        write_csv(a.export_directory/(name+'_timeline.csv'),sampled)
        invalid=sum(not r['gaze_valid'] for r in sampled)
        result=dict(trial=trial,clip=clip,phase=group[0]['phase'],fps=a.fps,
                    input_frames=len(group),output_frames=len(sampled),
                    source_duration=duration,analysis_duration=len(sampled)/a.fps,
                    unverified_gaze_frames=invalid,
                    reconstruction_kind=group[0].get('reconstruction_kind','recorded_render_states'),
                    timing='application timestamp proxy; not measured scanout',
                    held_gaze_override=a.allow_held_gaze,
                    gaze_file_kind=gaze_kind,
                    gaze_validity_history_complete=(gaze_kind=='tracker_synchronized_time'),
                    target_appearance=group[0].get('target_appearance','recorded'),
                    texture_timing=group[0].get('texture_timing','recorded'),
                    display=a.display,diagonal_inches=a.diagonal_inches,distance_m=a.distance_m)
        if a.score:
            if any(float(r['show_shading']) for r in group):
                raise ValueError('Diagnostic shading was enabled in this clip; do not score as a normal stimulus.')
            if invalid and not a.allow_held_gaze:
                result['score_skipped']=f'{invalid} frames have invalid/stale/unverified gaze; inspect timeline before scoring.'
            else:
                result.update(score_frames(a.export_directory,group,sampled,a.fps,a.display,a.diagonal_inches,a.distance_m))
        results.append(result)
        print(json.dumps(result,indent=2))
    (a.export_directory/f'evaluation_{a.fps:g}fps.json').write_text(json.dumps(results,indent=2)+'\n')

if __name__=='__main__': main()
