// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function run()
{
  camera_set_pos(1030, 330);
}

function meet_spider()
{
  cutscene_begin();

  camera_continue_path();
  camera_add_point(600, 440, 1.5);
  camera_end_path();
  wait_for_camera();
  wait(1);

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
