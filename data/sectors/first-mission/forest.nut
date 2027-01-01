// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function run()
{
  local yagor = Dialog(TOP, "Yagor", "images/portraits/yagor.sprite");

  camera_set_pos(1150, 180);
  cutscene_begin();
  wait(1.5);
  yagor.show("Ok Jane, this is as far as I can bring you, you have to make the rest on your own. I'll stay in contact.");
  cutscene_end();
}

function enter_cave()
{
  set_sector("sectors/first-mission/cave.wst");
}

/* EOF */
