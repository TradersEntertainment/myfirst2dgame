# Sandbox chapter solution. Every puzzle in order; see DATA_FORMATS.md appendix for the design.
chapter sandbox
seed 7
wait_until !locked() timeout 10
dump arrive
# 1. wake Lokum with the bell, pick up the corn
goto bell
press interact
wait_until state(lokum, follow) timeout 5
goto corn
press interact
expect holding(corn)
# 2. corn on the perch; the rooster walks over; turn time to first light -> he crows
goto perch_use
press interact
wait_until state(rooster, perched) timeout 30
turn_to 6.0
wait_until crowed timeout 10
# 3. stairs up to the terrace, take the taper, light it from Lokum's candle, light the brazier
goto taper
press interact
expect holding(taper)
wait_until dist(lokum) < 1.5 timeout 15
press interact
expect taper.lit
goto brazier_use
press interact
expect brazier_lit
# 4. the sundial: turn time until the gnomon's shadow hits the mark; the small gear appears
goto n_b
turn_to 6.5
wait_until sundial.on timeout 5
goto gear_small
press interact
expect holding(gear_small)
# 5. through the door: gears and the code
goto door_out
press up
wait_until on(s_room) timeout 5
goto peg_a
press interact
goto gear_big
press interact
goto peg_b
press interact
wait_until gears_done timeout 5
goto press_sun
press interact
goto press_star
press interact
goto press_moon
press interact
wait_until holding(ticket) timeout 5
goto door_in
press up
wait_until on(s_bc) || on(s_ab) timeout 5
# 6. send Lokum through the tunnel to open the latch
goto paw
press companion
wait_until latch_open timeout 30
press companion
wait_until state(lokum, follow) || state(lokum, pack) timeout 30
# 7. Lokum stays on the plate; rotate the mirrors; sun at about 06:30
goto plate_spot
press companion
wait_until weight(plate_zone) >= 1 timeout 20
goto m1_turn
press interact
wait 0.3
press interact
wait 0.3
press interact
goto m2_turn
press interact
wait 0.3
press interact
turn_to 6.5
wait_until beam_done timeout 10
dump beam
# 8. board the balloon, ride, turn the sky to the chapter's hour
press companion
goto basket
press interact
wait_until landed timeout 60
turn_to 6.08
wait_until finale_started timeout 10
dump finale
end
