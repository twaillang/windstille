(windstille-titlescreen
 (size 1280 800)
 (sky (top 0.039 0.055 0.133) (bottom 0.165 0.227 0.416) (horizon 200))
 (snow (image "images/particles/snow.png") (bottom 190) (count 150)
       (size 4 9) (speed 14 34) (drift 7)
       (flakes 180 197 12 13  89 5 12 11  246 67 10 10  39 110 12 11))
 (planet (image "images/planet.jpg") (center 405 293) (radius 231 238)
         (pos 870 -46) (width 190) (bob 5))
 (rock (image "images/decal/mine_background.png") (size 384 192) (top 190) (brightness 0.55))
 (ground (image "images/decal/mine_ground.png") (size 400 40) (top 172))

 (scenery
  (prop (image "images/decal/plant2.png") (height 92) (pos 60 190))
  (prop (image "images/decal/stone4.png") (height 46) (pos 170 190))
  (prop (image "images/decal/plant1.png") (height 44) (pos 240 190))
  (prop (image "images/decal/stone4.png") (height 40) (pos 1000 190))
  (prop (image "images/decal/plant3.png") (height 98) (pos 1110 190))
  (prop (image "images/decal/elevator_engine.png") (width 300) (pos 490 193))
  (prop (image "images/logo_large.png") (width 430) (pos 36 144)))

 (elevator
  (image "images/decal/elevator.png") (height 128) (x 590)
  (shaft 575 130) (cable 639 3) (duration 0.9)
  (passenger "images/portraits/jane.png") (passenger-size 36) (window 38 53 25 33)
  (wheel "images/decal/elevator_wheel.png") (wheel-pos 598 50) (wheel-width 84) (wheel-turn 220))

 (floors
  (top 212) (step 142) (height 128)
  (left 40 535) (right 705 535)
  (slab "images/decal/ground.png") (slab-height 14)
  (post "images/decal/mine_tree1.png") (post-width 16)
  (glow "images/light3.png") (glow-color 1.0 0.72 0.38 0.5)
  (dark 0.289 0.323 0.425) (fade 0.25))

 (labels
  (font "fonts/Vera.ttf") (x 0.07)
  (color 0.74 0.77 0.82) (selected-color 1.0 1.0 1.0)
  (glow 0.1) (shadow 0.13)
  (fade-time 0.15) (fade-margin 4)
  (fade-pos 0 0.035 0.06 0.12 0.22 0.31 0.45 0.60 0.75 1)
  (fade-alpha 0.93 0.85 0.70 0.47 0.36 0.24 0.18 0.10 0.07 0))

 (rooms
  (room
   (name "story") (label "Story Mode") (font-size 38) (floor 0)
   (left
    (wall "images/objects/bluewall.png") (wall-size 150 128)
    (props
     (prop (image "images/objects/locker.png") (height 104) (pos 300 0))
     (prop (image "images/objects/bed.png") (height 50) (pos 372 0))
     (prop (image "images/objects/painting3.png") (height 48) (pos 390 62))))
   (right
    (wall "images/objects/bluewall.png") (wall-size 150 128)
    (props
     (prop (image "images/titlescreen_hero.png") (height 116) (pos 70 0))
     (prop (image "images/objects/painting2.png") (height 58) (pos 170 46))
     (prop (image "images/objects/plant.png") (height 70) (pos 300 0))
     (prop (image "images/objects/elevatordoor.png") (height 120) (pos 330 0))
     (prop (image "images/objects/box.png") (height 44) (pos 460 0)))))
  (room
   (name "scenario") (label "Select Scenario") (font-size 24) (floor 1)
   (left
    (wall "images/decal/wall3.png") (wall-size 43 128) (wall-brightness 0.8)
    (props
     (prop (image "images/decal/terminal.png") (height 92) (pos 232 0))
     (prop (image "images/decal/board.png") (height 100) (pos 330 14))
     (prop (image "images/decal/cabinet2.png") (height 76) (pos 452 0)))))
  (room
   (name "options") (label "Options") (font-size 24) (floor 1)
   (right
    (wall "images/decal/tunnelplate.png") (wall-size 128 128) (wall-brightness 1.7)
    (props
     (prop (image "images/decal/container_gate.png") (height 66) (pos 210 40))
     (prop (image "images/decal/unit1.png") (height 112) (pos 290 0))
     (prop (image "images/decal/unit1.png") (height 112) (pos 338 0))
     (prop (image "images/decal/ventilation2.png") (height 60) (pos 400 50))
     (prop (image "images/decal/steelbox.png") (height 56) (pos 420 0)))))
  (room
   (name "credits") (label "Credits") (font-size 24) (floor 2)
   (left
    (wall "images/decal/bar_background.png") (wall-size 96 128) (wall-brightness 0.8)
    (props
     (prop (image "images/portraits/barrobot.png") (height 70) (pos 390 52) (motion "bob"))
     (prop (image "images/objects/bar/stool.png") (height 56) (pos 284 0))
     (prop (image "images/objects/bar/stool.png") (height 56) (pos 320 0))
     (prop (image "images/decal/bar_lamp.png") (height 62) (pos 300 66) (motion "sway"))
     (prop (image "images/decal/bar_lamp.png") (height 62) (pos 410 66) (motion "sway"))
     (prop (image "images/objects/bar.png") (height 62) (pos 360 0)))))
  (room
   (name "help") (label "Help") (font-size 24) (floor 2)
   (right
    (wall "images/decal/walltiles.png") (wall-size 96 96) (wall-brightness 0.62)
    (props
     (prop (image "images/decal/board.png") (height 88) (pos 220 20))
     (prop (image "images/objects/painting4.png") (height 76) (pos 330 40))
     (prop (image "images/objects/plant.png") (height 74) (pos 390 0))
     (prop (image "images/decal/sink.png") (height 46) (pos 430 30)))))
  (room
   (name "tests") (label "Test Screens") (font-size 24) (floor 3)
   (left
    (wall "images/decal/container_background.png") (wall-size 128 128) (wall-brightness 0.95)
    (props
     (prop (image "images/spider_mine.png") (height 30) (pos 270 0) (motion "twitch"))
     (prop (image "images/decal/rooflamp.png") (height 60) (pos 340 68))
     (prop (image "images/hedgehog.png") (height 34) (pos 425 0))
     (prop (image "images/objects/box.png") (height 50) (pos 484 0))
     (prop (image "images/objects/box.png") (height 50) (pos 478 50)))))
  (room
   (name "quit") (label "Quit") (font-size 24) (floor 3)
   (right
    (wall "images/decal/citywall.png") (wall-size 200 200) (wall-brightness 0.9)
    (props
     (prop (image "images/exit.png") (height 54) (pos 276 60))
     (prop (image "images/decal/door.png") (height 120) (pos 300 0))
     (prop (image "images/decal/bench.png") (height 58) (pos 400 0))
     (prop (image "images/decal/city_houseairvent.png") (height 46) (pos 420 70)))))))

;; EOF ;;
