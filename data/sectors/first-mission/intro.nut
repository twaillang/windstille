// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function fade_in_out(r,g,b)
{
  fadeout(0.2, r,g,b);
  wait_for_fade();
  wait(1)
    caption_clear();
  fadein(3);
  wait_for_fade();
}

function run()
{
  render_mask_set(0);
  wait(1);
  caption_add(VCENTER, "First Mission");
  wait_for_dialog();
  fadeout(0);
  render_mask_set(RENDER_MASK_ALL);

  spawn_object("earth", { name="planet", z_pos=1001 });

  camera_set_active(false);
  camera_set_pos(-98.0, 39.0);
  camera_set_zoom(2.8);
  fadein(1);
  wait_for_fade();
  cutscene_begin();
  wait(1.5);

  caption_add(BOTTOM, "Location: USA");
  wait_for_dialog();

  play_sound("sounds/pan_swoop.wav");
  camera_continue_path();
  camera_add_point(-42.0, 72.0, 3.2);
  camera_end_path();
  wait_for_camera();

  caption_add(BOTTOM, "Location: Greenland");
  wait_for_dialog();

  play_sound("sounds/pan_swoop_long.wav");
  camera_continue_path();
  camera_add_point(-10.0, -76.0, 2.3);
  camera_end_path();
  wait_for_camera();

  caption_add(BOTTOM, "Location: Antarctica");
  wait_for_dialog();

  play_sound("sounds/pan_swoop_long.wav");
  camera_continue_path();
  camera_add_point(-20.0, 14.0, 1.0);
  camera_end_path();
  wait(0.8);

  caption_add(BOTTOM, "The Big Boom. Humanity found out it could travel to the stars, and it did, en masse.");

  wait_for_dialog();
  fade_in_out(1,0,0)

    caption_add(BOTTOM, "But it didn't take long for it to turn into The Big Bust. The guilds, the governments and the corporations staked out the best worlds.");

  wait_for_dialog();
  fade_in_out(1,1,1)

    caption_add(BOTTOM, "Still, many individuals took their chances, even without military hardware and terraformers. Most worlds were so barren or so dangerous that whole colonies died out. In the Free Colonies that survive, life isn't easy.");

  wait_for_dialog();

  caption_end();

  fadeout(1);
  wait_for_fade();
  set_sector("sectors/first-mission/home.wst");
}

/* EOF */
