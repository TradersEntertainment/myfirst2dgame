# Hour Garden (Saat Bahcesi): the readability slice of CORE_DELTA 6, played by the real core.
# Every dump is one frame of the slice (Lale at x 6, the fixed "street" shot); st_sim writes
# <dump-dir>/<name>.json. Order: foil t0d t1 t2 t0n t3 t4 (T6, the decoy, is hand-placed only:
# an incoherent state the rules cannot produce). Rules cited from docs/design/MECHANIC.md.
chapter sandbox_hour
seed 1
wait_until arrived timeout 5
# --- Foil (20:00): a plain lamp lit at the sky's own hour; nothing of the place inside it
kindle sky
expect lokum.flame && !kept(lokum)
goto taper_tin
press interact
expect holding(taper)
meet lokum
expect taper.lit
meet foil_lamp
expect foil_lamp.lit && !kept(foil_lamp)
goto taper_tin
press interact
expect !holding(taper) && !taper.lit
goto n_view
wait 1.5
dump foil
put_out foil_lamp
expect !foil_lamp.lit
# --- T0d (12:00): quiet pools only - Lokum settled at cottage 2, lamp 3 lit, both at the sky's hour
turn_to 12.0
kindle sky
goto paw_2
press companion
wait_until lokum.settled timeout 20
goto taper_tin
press interact
meet lokum
meet c3_lamp
expect c3_lamp.lit && !kept(c3_lamp) && !kept(lokum)
goto taper_tin
press interact
goto n_view
wait 1.5
expect hour_at(c2_window, 8.5, 15.5) && hour_at(c3_window, 8.5, 15.5)
dump t0d
# --- T1 (12:00): Lokum kindled through the Dawn lens at cottage 2 (R1.3c, R8)
kindle dawn
goto n_view
wait 1.5
expect hour_at(c2_window, 5.75, 8.5) && state(c2_cat, at_door) && !hour_at(c3_window, 5.75, 8.5)
dump t1
# --- T2 (12:00): the taper carries his Dawn to lamp 3 (the younger flame gives, R2.2); Lokum walks away
goto taper_tin
press interact
meet lokum
expect band(flame_hour(taper)) == 2
meet c3_lamp
expect band(flame_hour(c3_lamp)) == 2
goto taper_tin
press interact
goto n_view
press companion
wait_until state(lokum, follow) timeout 10
wait 3.0
expect hour_at(c3_window, 5.75, 8.5) && hour_at(c2_window, 8.5, 15.5)
dump t2
# --- T0n (20:00): quiet pools only again
put_out c3_lamp
expect !c3_lamp.lit
turn_to 20.0
kindle sky
goto paw_2
press companion
wait_until lokum.settled timeout 20
goto n_view
wait 1.5
expect !kept(lokum) && hour_at(c2_window, 19.5, 21.0)
dump t0n
# --- T3 (20:00): Lokum kindled with Noon at cottage 2
kindle noon
goto n_view
wait 1.5
expect hour_at(c2_window, 8.5, 15.5) && state(c2_cat, sprawled)
dump t3
# --- T4 (20:00): a street of hours - lamp 1 Dawn, Lokum Noon at 2, cottage 3 the sky's blue hour, lamp 4 Evening
goto taper_tin
press interact
kindle dawn
meet lokum
meet c1_lamp
expect band(flame_hour(c1_lamp)) == 2
turn_to 22.0
kindle sky
meet lokum
expect band(flame_hour(taper)) == 6
meet c4_lamp
expect band(flame_hour(c4_lamp)) == 6
goto taper_tin
press interact
turn_to 20.0
kindle noon
goto n_view
wait 1.5
dump t4
wait_until street_ready timeout 5
wait 5
end
