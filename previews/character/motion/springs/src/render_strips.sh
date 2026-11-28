#!/bin/bash
cd /home/user/myfirst2dgame/pipeline
D=/tmp/claude-0/-home-user-myfirst2dgame/15480a4c-07ce-5a01-8ddb-a63250d70878/scratchpad/lb/dumps/strip
r() { # dump t0 t1 n view_h out title
  OMP_NUM_THREADS=2 nice -n 10 /opt/sunturn/venv/bin/python -m charmotion.render strip --dump $1 --t0 $2 --t1 $3 --n $4 --view-h $5 --cell 200x300 --samples 8 --out $6 --title "$7" > /tmp/claude-0/-home-user-myfirst2dgame/15480a4c-07ce-5a01-8ddb-a63250d70878/scratchpad/lb/out/strip_$(basename $6).log 2>&1
  echo "$(date +%T) $6 $?"
}
for v in before after after_springs; do
  case $v in before) S=before_seq; P=before_stop; W=before_wind;; after) S=after_seq; P=after_stop; W=after_wind;; after_springs) S=after_seq_springs; P=after_stop_springs; W=after_wind;; esac
  r $D/$S/d.json 4.55 4.85 10 3.0 /home/user/myfirst2dgame/previews/character/motion/springs/strips/landing_$v.png "landing $v"
  r $D/$P/d.json 1.30 2.40 12 2.6 /home/user/myfirst2dgame/previews/character/motion/springs/strips/stop_$v.png "stop $v"
  r $D/$S/d.json 3.88 4.33 10 3.2 /home/user/myfirst2dgame/previews/character/motion/springs/strips/jump_$v.png "jump $v"
  r $D/$S/d.json 3.00 3.70 10 2.6 /home/user/myfirst2dgame/previews/character/motion/springs/strips/run_$v.png "run $v"
  r $D/$S/d.json 6.26 6.70 10 2.6 /home/user/myfirst2dgame/previews/character/motion/springs/strips/strike_$v.png "strike $v"
  [ $v != after_springs ] && r $D/$W/d.json 0.0 2.0 10 2.6 /home/user/myfirst2dgame/previews/character/motion/springs/strips/wind_$v.png "wind $v"
done
echo DONE
