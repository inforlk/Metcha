// Generado por tools/make_panel.py; milímetros.
#pragma once
#include <rack.hpp>
namespace L {
static const rack::math::Vec P1[6] = {{9.803f, 74.300f}, {32.310f, 74.300f}, {54.817f, 74.300f}, {77.323f, 74.300f}, {99.830f, 74.300f}, {122.337f, 74.300f}};
static const rack::math::Vec P2[6] = {{19.903f, 74.300f}, {42.410f, 74.300f}, {64.917f, 74.300f}, {87.423f, 74.300f}, {109.930f, 74.300f}, {132.437f, 74.300f}};
static const rack::math::Vec DEPTH[6] = {{9.803f, 85.000f}, {32.310f, 85.000f}, {54.817f, 85.000f}, {77.323f, 85.000f}, {99.830f, 85.000f}, {122.337f, 85.000f}};
static const rack::math::Vec MIX[6] = {{19.903f, 85.000f}, {42.410f, 85.000f}, {64.917f, 85.000f}, {87.423f, 85.000f}, {109.930f, 85.000f}, {132.437f, 85.000f}};
static const rack::math::Vec CV[6] = {{9.803f, 98.200f}, {32.310f, 98.200f}, {54.817f, 98.200f}, {77.323f, 98.200f}, {99.830f, 98.200f}, {122.337f, 98.200f}};
static const rack::math::Vec GATE[6] = {{19.903f, 98.200f}, {42.410f, 98.200f}, {64.917f, 98.200f}, {87.423f, 98.200f}, {109.930f, 98.200f}, {132.437f, 98.200f}};
static const rack::math::Vec M_IN_L(9.500f, 114.400f);
static const rack::math::Vec M_IN_R(19.100f, 114.400f);
static const rack::math::Vec M_CLOCK(30.108f, 114.400f);
static const rack::math::Vec M_RESET(39.708f, 114.400f);
static const rack::math::Vec M_VARY(50.716f, 114.400f);
static const rack::math::Vec M_SCENE(60.316f, 114.400f);
static const rack::math::Vec M_MIX(71.824f, 114.400f);
static const rack::math::Vec M_MIX_CV(81.924f, 114.400f);
static const rack::math::Vec M_SEND(92.932f, 114.400f);
static const rack::math::Vec M_RTN(102.532f, 114.400f);
static const rack::math::Vec M_CURVES(113.540f, 114.400f);
static const rack::math::Vec M_OUT_L(123.140f, 114.400f);
static const rack::math::Vec M_OUT_R(132.740f, 114.400f);
static const rack::math::Rect CURVE(rack::math::Vec(4.200f, 10.900f), rack::math::Vec(63.000f, 31.000f));
static const rack::math::Rect STEPS(rack::math::Vec(69.600f, 10.900f), rack::math::Vec(68.440f, 31.000f));
static const rack::math::Rect ROUTE(rack::math::Vec(4.200f, 44.600f), rack::math::Vec(133.840f, 21.600f));
static const float COLUMN[6] = {10.653f, 33.160f, 55.667f, 78.173f, 100.680f, 123.187f}; // centros de las ranuras dentro de ROUTE
static const float KNOB_SPREAD = 5.05f; // del centro de la ranura a cada mando
}
