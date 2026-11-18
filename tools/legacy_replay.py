"""Audit legacy logs; optionally make an EXPLICITLY APPROXIMATE static-background replay.
This cannot recover the unlogged texture frame index or blink/arrow state.
"""
import argparse
import csv
import json
import math
import shutil
from pathlib import Path

ACTIVE = {'Fixed', 'FoveaFlex', 'Not Foveated'}

def read_csv(path):
    with Path(path).open(newline='', encoding='utf-8-sig') as f:
        return [{k.strip(): v.strip() for k, v in row.items()} for row in csv.DictReader(f)]

def write_csv(path, rows):
    if not rows:
        raise ValueError('Nothing to write')
    with Path(path).open('w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=sorted(rows[0]))
        w.writeheader(); w.writerows(rows)

def fingerprint(path):
    h = 14695981039346656037
    with Path(path).open('rb') as f:
        while block := f.read(65536):
            for b in block:
                h = ((h ^ b) * 1099511628211) & ((1 << 64) - 1)
    return f'{h:016x}'

def split_clips(rows):
    clips, current = [], None
    count = {}
    for i, r in enumerate(rows):
        active = r['phase'] in ACTIVE
        key = (r['trial'], r['phase']) if active else None
        if current and key != current['key']:
            current['end_index'] = i
            clips.append(current); current = None
        if active and current is None:
            count[r['trial']] = count.get(r['trial'], 0) + 1
            current = dict(key=key, start_index=i, clip=count[r['trial']])
    if current:
        raise ValueError('Final active clip has no following boundary timestamp')
    return clips

def audit(rows):
    clips = split_clips(rows)
    summary = []
    for c in clips:
        a, b = c['start_index'], c['end_index']
        r = rows[a]
        radii = [float(x.get('current_radius', x['radius'] if x['phase']=='Fixed' else 0)) for x in rows[a:b]]
        duration = float(rows[b]['timestamp']) - float(r['timestamp'])
        summary.append(dict(trial=int(r['trial']), clip=c['clip'], phase=r['phase'],
                            configured_radius=float(r['radius']), saccade_type=r['saccade_type'],
                            first_log_row=a, end_log_row_exclusive=b, frames=b-a,
                            start_time=float(r['timestamp']), end_time=float(rows[b]['timestamp']),
                            duration=duration, mean_logged_fps=(b-a)/duration,
                            minimum_radius=min(radii), maximum_radius=max(radii),
                            target_positions=json.dumps(sorted({(float(x['target_x']),float(x['target_y'])) for x in rows[a:b]}))))
    return summary

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('frame_log', type=Path)
    p.add_argument('output', type=Path)
    p.add_argument('--assume-static-texture', type=Path,
                   help='Explicit approximation: use this SAME texture for all frames; unknown original texture phase is not recovered.')
    p.add_argument('--shaders', type=Path, default=Path(__file__).resolve().parents[1]/'shaders')
    p.add_argument('--width', type=int, default=1920)
    p.add_argument('--height', type=int, default=1080)
    p.add_argument('--diagonal-inches', type=float, default=22)
    p.add_argument('--distance-mm', type=float, default=600)
    p.add_argument('--medium', type=int, default=2)
    p.add_argument('--low', type=int, default=4)
    a = p.parse_args()
    if a.output.exists():
        p.error('Use a new output directory; existing files are never overwritten.')
    rows = read_csv(a.frame_log)
    times = [float(r['timestamp']) for r in rows]
    if any(y <= x for x,y in zip(times,times[1:])):
        p.error('Timestamps are not strictly increasing.')
    summary = audit(rows)
    a.output.mkdir(parents=True)
    write_csv(a.output/'clips.csv',summary)
    notes = dict(source=str(a.frame_log), frames=len(rows), trials=len({r['trial'] for r in rows}),
                 clips=len(summary), exact_replay_possible=False,
                 recoverable=['trial/clip order', 'target locations', 'predicted rendering center', 'current_radius for main experiment'],
                 missing=['texture ordering and frame index', 'target blink/arrow state', 'physical presentation timestamps', 'full numerical precision', 'raw gaze validity history'],
                 timestamp_kind='legacy pre-render application timestamp',
                 task='The supplied C++ prompt asks which clip has foveation, not which has better quality.')
    (a.output/'audit.json').write_text(json.dumps(notes,indent=2)+'\n')
    print(json.dumps(notes,indent=2))
    if not a.assume_static_texture:
        return
    from PIL import Image
    with Image.open(a.assume_static_texture) as image:
        tw, th = image.size
    w,h = a.width,a.height
    cw,ch = min(tw,w),min(th,h)
    diag_px = math.hypot(w,h)
    mm_per_px = a.diagonal_inches*25.4/diag_px
    def px(deg): return a.distance_mm*math.tan(math.radians(float(deg)))/mm_per_px
    def norm(deg, extent): return px(deg)/extent + .5
    clip_for_row = {}
    for c in split_clips(rows):
        for i in range(c['start_index'],c['end_index']): clip_for_row[i]=c['clip']
    converted=[]
    for i,r in enumerate(rows):
        rad = float(r.get('current_radius',r['radius'] if r['phase']=='Fixed' else 0))
        if r['phase']=='FoveaFlex' and 'current_radius' not in r:
            raise ValueError('Adaptive replay requires logged current_radius.')
        state=dict(schema_version=2, reconstruction_kind='approximate_static_background_no_target',
                   frame_id=i+1, trial=int(r['trial']), clip=clip_for_row.get(i,0), phase=r['phase'],
                   update_time=times[i], render_done_time=times[i], swap_return_time=times[i],
                   width=w,height=h,content_width=cw,content_height=ch,
                   quality_medium=a.medium,quality_low=a.low,texture_index=0,
                   crop_min_x=(tw-cw)/(2*tw),crop_max_x=1-(tw-cw)/(2*tw),
                   crop_min_y=(th-ch)/(2*th),crop_max_y=1-(th-ch)/(2*th),
                   render_gaze_x=norm(r['predicted_x'],w),render_gaze_y=norm(r['predicted_y'],h),
                   radius_x=px(rad)/w,radius_y=px(rad)/h,
                   target_x=px(r['target_x'])+w/2,target_y=px(r['target_y'])+h/2,
                   next_target_x=0,next_target_y=0,has_next_target=0,show_arrow=0,
                   target_visible=0,show_shading=0, # deliberately omit unknown target appearance in BOTH paired images
                   raw_gaze_x=norm(r['raw_gaze_x'],w),raw_gaze_y=norm(r['raw_gaze_y'],h),
                   pf_gaze_x=norm(r['pf_gaze_x'],w),pf_gaze_y=norm(r['pf_gaze_y'],h),
                   gaze_sample_time=-1,gaze_sample_sequence=0)
        converted.append(state)
    write_csv(a.output/'render_state.csv',converted)
    write_csv(a.output/'textures.csv',[dict(index=0,filename=a.assume_static_texture.name,fnv1a64=fingerprint(a.assume_static_texture))])
    shutil.copytree(a.shaders,a.output/'shaders')
    (a.output/'replay_info.txt').write_text('APPROXIMATE legacy reconstruction. Static background explicitly assumed; target omitted.\n'
        'swap_return_time is populated with legacy PRE-RENDER timestamps; physical scanout is unknown.\n'
        'Rendering center/radius/target positions are reconstructed from rounded DVA fields.\n'
        'Do not describe this as an exact replay or original exposure capture.\n')
    print('Created approximate replay session. Texture directory for --replay:',a.assume_static_texture.resolve().parent)

if __name__ == '__main__':
    main()
