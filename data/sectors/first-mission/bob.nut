// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

function run()
{
  local jane = Dialog(TOP, "Jane", "images/portraits/jane.sprite");
  local bob = Dialog(TOP, "Bob", "images/portraits/bob.sprite");
  local miner = Dialog(TOP, "Miner", "images/portraits/worker.sprite");
  local yagor = Dialog(TOP, "Yagor", "images/portraits/yagor.sprite");

  if (is_objective_given("Find miner"))
    {
      bob.show("Here ya go. You know NorStar can't pay much...");
      return;
    }

  cutscene_begin();

  jane.show("Hi, Bob.");
  bob.show("Jane! I thought you were dead. Looks like one of our boys got into trouble. He ended up trapped in the northern forest. We got the emergency call half an hour ago.");
  jane.show("Doesn't Northern Star take care of this?");
  bob.show("Don't ask me, ask them...");
  miner.show("Are you kidding? I'm gonna risk my neck for that poor bastard? Only an idiot goes into that forest.");
  jane.show("I can't believe you'd just abandon him there!");
  miner.show("What do you care? You're just a damn mercenary.");
  jane.show("I guess I can't expect much from a drunken miner. Anyway, I'll find him. Where was he when he sent the distress signal?");
  bob.show("Here ya go. You know NorStar can't pay much...");

  objective_complete("Go to bar");
  add_objective("Find miner", "You must find the miner in the northern forest");
  wait(1);

  yagor.show("Got something?");
  jane.show("Everything's set, boss, looks like we have a job. Come and get me.");
  yagor.show("Okay, meet me on the roof.");

  objects.barexit.set_active(true);
  cutscene_end();
}

/* EOF */
