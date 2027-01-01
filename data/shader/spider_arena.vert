// SPDX-FileCopyrightText: 2027 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

uniform mat4 u_mvp;

attribute vec2 a_position;
attribute vec2 a_texcoord;

varying vec2 v_texcoord;

void main()
{
  v_texcoord = a_texcoord;
  gl_Position = u_mvp * vec4(a_position, 0.0, 1.0);
}
/* EOF */
