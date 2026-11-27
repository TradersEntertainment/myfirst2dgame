# Calibration chapter: the platform screenshot reference. Dump the start frame, walk, finish.
chapter calibration
seed 1
dump start
expect pos_x(lale) < -3.5
walk right until pos_x(lale) >= 0 timeout 5
dump centre
walk right until pos_x(lale) >= 5 timeout 5
end
