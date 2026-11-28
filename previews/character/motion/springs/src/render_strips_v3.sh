#!/bin/bash
# lale-body close-out strips (pole hidden): nice 10, two threads, one at a time.
LB=/tmp/claude-0/-home-user-myfirst2dgame/15480a4c-07ce-5a01-8ddb-a63250d70878/scratchpad/lb
D3=$LB/dumps/strip3; D2=$LB/dumps/strip
O=/home/user/myfirst2dgame/previews/character/motion/springs/strips_v3
mkdir -p $O $LB/out
cd /home/user/myfirst2dgame/pipeline
r() { # dump t0 t1 n view_h out title
  OMP_NUM_THREADS=2 nice -n 10 /opt/sunturn/venv/bin/python /home/user/myfirst2dgame/previews/character/motion/springs/src/render_np.py strip --dump $1 --t0 $2 --t1 $3 --n $4 --view-h $5 --cell 200x300 --samples 8 --out $6 --title "$7" > $LB/out/strip3_$(basename $6).log 2>&1
  echo "$(date +%T) $6 $?"
}
want=${1:-all}
if [ $want = all ] || [ $want = blind ]; then
r $D3/after_seq/d.json 4.43 4.80 12 3.0 $O/landing_after.png "landing after (v3)"
r $D2/before_seq/d.json 4.43 4.80 12 3.0 $O/landing_before.png "landing before"
r $D3/after_seq/d.json 3.00 3.70 10 2.6 $O/run_after.png "run after (v3)"
r $D2/before_seq/d.json 3.00 3.70 10 2.6 $O/run_before.png "run before"
r $D3/after_turn/d.json 1.90 2.70 12 2.6 $O/turn_after.png "turn after (v3)"
r $D3/before_turn/d.json 1.90 2.70 12 2.6 $O/turn_before.png "turn before"
fi
if [ $want = all ] || [ $want = rest ]; then
r $D3/after_kneel/d.json 1.70 3.10 12 2.6 $O/kneel_after.png "kneel after (v3)"
r $D3/before_kneel/d.json 1.70 3.10 12 2.6 $O/kneel_before.png "kneel before"
r $D3/after_wind/d.json 0.0 3.0 10 2.6 $O/wind_after.png "wind after (v3, gusts 0-6 m/s)"
r $D3/before_wind/d.json 0.0 3.0 10 2.6 $O/wind_before.png "wind before (gusts 0-6 m/s)"
r $D3/after_seq/d.json 3.88 4.33 10 3.2 $O/jump_after.png "jump after (v3)"
r $D3/after_stop/d.json 1.30 2.40 12 2.6 $O/stop_after.png "stop after (v3)"
r $D3/after_seq/d.json 6.26 6.70 10 2.6 $O/strike_after.png "strike after (v3)"
fi
echo DONE
