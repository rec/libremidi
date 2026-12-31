#include <libremidi/config.hpp>
#include <libremidi/backends/winmm/error_domain.hpp>

#include <cstdio>

namespace
{
unsigned queries{};
MMRESULT capabilities(UINT_PTR index, auto* caps, UINT)
{
  ++queries;
  if (index == 1)
    return MMSYSERR_BADDEVICEID; // Leave the output untouched.
  *caps = {};
  caps->szPname[0] = 'A';
  return MMSYSERR_NOERROR;
}
}

#undef midiInGetDevCaps
#undef midiOutGetDevCaps
#define midiInGetDevCaps capabilities
#define midiOutGetDevCaps capabilities
#define midiInGetNumDevs() 3u
#define midiOutGetNumDevs() 3u
#include <libremidi/backends/winmm/observer.hpp>
#undef midiInGetDevCaps
#undef midiOutGetDevCaps
#undef midiInGetNumDevs
#undef midiOutGetNumDevs

int main()
{
  unsigned errors{};
  libremidi::observer_winmm observer{
      {.on_error = [&](auto&&...) { ++errors; }}, {}};
  const auto valid = [](const auto& ports) {
    return ports.size() == 2 && ports[0].port == 0 && ports[1].port == 2
           && ports[0].display_name == "A 1" && ports[1].display_name == "A 2";
  };
  if (!valid(observer.get_input_ports()) || !valid(observer.get_output_ports())
      || errors != 2 || queries != 6)
  {
    std::fprintf(stderr, "Expected two valid ports and one failed query per direction\n");
    return 1;
  }
}
