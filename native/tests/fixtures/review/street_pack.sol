chapter street
seed 3
wait 1
# EVENING (20:00): carry the evening to the baker's yard lamp
kindle sky
expect band(lokum.flame_hour) == 5
goto taper_tin
press interact
meet lokum
expect band(flame_hour(taper)) == 5
meet yard_lamp
expect band(flame_hour(yard_lamp)) == 5
goto taper_tin
press interact
expect !holding()
expect t
# MORNING: turn through midnight to 07:30
turn_to 7.5 timeout 30
wait_until yard_open timeout 5
wait_until ladder_out timeout 30
expect band(flame_hour(yard_lamp)) == 5
# a morning flame for the door lamp
kindle sky
expect band(lokum.flame_hour) == 2
goto taper_tin
press interact
meet lokum
expect band(flame_hour(taper)) == 2
meet door_lamp
expect band(flame_hour(door_lamp)) == 2
# EVENING again: the door lamp still burns 07:30
turn_to 20.5 timeout 30
wait_until upper_open timeout 5
goto upper_door
press up
end
