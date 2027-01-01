// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function run()
{
  camera_set_pos(1030, 330);
}

function meet_spider()
{
  if (!is_objective_given("Kill spider"))
  {
    add_objective("Kill spider", "You must kill the spider at the end of the level");
    cutscene_begin();

    camera_continue_path();
    camera_add_point(600, 440, 1.5);
    camera_end_path();
    wait_for_camera();
    wait(0.8);

    camera_continue_path();
    camera_add_point(720, 440, 1.0);
    camera_end_path();
    wait_for_camera();
    camera_set_active(true);

    cutscene_end();
  }
}

function spider_defeated()
{
  objective_complete("Kill spider");
  cutscene_begin();
  wait(1.0);

  fadeout(1);
  wait_for_fade();
  render_mask_set(0);
  fadein(0.1);
  wait(0.5);

  caption_add(VCENTER, "To be continued...");
  wait_for_dialog();
  quit_session();
}

/* EOF */
