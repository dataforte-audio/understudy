#pragma once

#ifndef US_UNDERSTUDY_H
#define US_UNDERSTUDY_H

#define USPLUGIN_URI "http://dataforte.net/plugins/understudy"

// Control ports in the order of the faust sliders in
// src/understudy.dsp (dsp2cc binds them by this enum) and of the DPF
// Parameters enum in plugins/Understudy/DistrhoPluginInfo.h.
// The audio ports are listed after the controls; they are not passed
// through connect_ports(), but keeping them named documents the DSP's
// mono in / mono out shape.
typedef enum
{
  OCT2,
  DIRECT,
  OCT1,
  EFFECTS_INPUT,
  EFFECTS_OUTPUT,
} PortIndex;

#endif // US_UNDERSTUDY_H
