// sf3 - the world map, title, party select and game clear functions that are native C++ in the retail
// build. Bodies are in src/hooks/worldmap/*.inc, compiled in src/hooks/sf3_worldmap.cpp, which
// includes this with its own definition of
//   SF3_WORLD(name, symbol, address, result, watch)
//     result: what the function returns (Int in r3, Float in f1, or Void)
//     watch: the memory it writes itself, for the check (see WatchFn in sf3_worldmap.cpp)
#include "sites/retail/worldmap_events_sites.h"
#include "sites/retail/worldmap_screens1_sites.h"
#include "sites/retail/worldmap_screens2_sites.h"
#include "sites/retail/worldmap_screens3_sites.h"
#include "sites/retail/worldmap_screens4_sites.h"
#include "sites/retail/worldmap_screens5_sites.h"
#include "sites/retail/worldmap_title_sites.h"
