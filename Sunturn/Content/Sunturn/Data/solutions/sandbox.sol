# Sandbox chapter solution. Every puzzle in order; see DATA_FORMATS.md appendix for the design.
chapter sandbox
seed 7
wait 0.1
wait_until !locked() timeout 10
# grandfather's opening page (notebook.open) appears after the title card; Interact closes it
# once its lines are written and its hold is over (DATA_FORMATS 5.13)
wait_until locked() timeout 10
wait 10
press interact
wait_until !locked() timeout 5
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
# 3. the hour-light: take the Dawn lens, kindle Lokum through it (R1.3c), carry his hour on the
#    taper (R2: the younger flame gives) to the dawn lamp (catch_if), the brazier and the incense.
#    Lokum does not follow up the stairs (s_stairs follow: false): he waits at their foot.
goto lens_case
press interact
# the lens action follows Lale's pick_up clip (lale_play is timed): wait for it
wait_until has_lens(dawn) timeout 3
kindle dawn
expect lokum.flame && band(lokum.flame_hour) == 2
goto taper
press interact
expect holding(taper)
meet lokum
expect taper.lit && flame_hour(taper) > 6.0
meet dawn_lamp
# the sky stands at 06:00, within quiet_h of the Dawn lens's 06:05: the lamp's pool is quiet (R5.2)
expect dawn_lamp_lit && dawn_lamp.lit && !kept(dawn_lamp)
meet brazier
expect brazier_lit
goto incense_use
press interact
expect incense_lit && !holding(taper) && !taper.lit
# a fresh flame from the sky (a match) replaces his Dawn hour (R1.4)
kindle sky
expect band(lokum.flame_hour) == 2 && lokum.flame_hour < 6.1
# 4. the sundial: turn time until the gnomon's shadow hits the mark; the small gear appears
goto n_b
turn_to 6.5
wait_until sundial.on timeout 5
# half an hour of forward sky has burnt the incense down (per: sky_forward, R6.7)
wait_until ember_rung timeout 5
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
# the finale walks the cat about 50 m at 1.5 m/s (actor_go is timed) before the lantern goes out
wait_until !old_lantern.lit timeout 60
end
