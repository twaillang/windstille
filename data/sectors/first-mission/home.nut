// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function run()
{
  local yagor = Dialog(TOP, "Yagor", "images/portraits/yagor.sprite");
  local jane = Dialog(TOP, "Jane", "images/portraits/jane.sprite");

  camera_set_pos(300, 150);
  camera_set_zoom(2.0);
  cutscene_begin();
  wait(1.5);

  caption_add(BOTTOM, "Location: Nugani");
  wait_for_dialog();
  wait(0.5);

  yagor.show("Hey, you feelin' re-coop-er-ated?");
  jane.show("I think so, why?");
  yagor.show("Not sure exactly, somethin' at Bob's. Do me a favor, head down and see what's up.");
  jane.show("I'm on my way.");

  add_objective("Go to bar", "You must see what's up at Bob's");
  cutscene_end();
}

/* EOF */
