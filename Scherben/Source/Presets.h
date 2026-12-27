#pragma once
#include "Engine.h"
#include <utility>

namespace scherben {
struct Preset { const char* name; std::vector<std::pair<int, float>> values; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Init", {} },
        { "Weiche Wolke", { {size,350},{rate,30},{spray,0.4f},{offset,0.3f},{rsend,0.45f},{rsize,0.85f},{mix,0.7f} } },
        { "Schimmer", { {size,250},{rate,25},{pa,0},{pb,12},{pc,12},{padx,0.6f},{pady,0.5f},{feedback,0.55f},{rsend,0.5f},{rsize,0.9f} } },
        { "Glassplitter", { {size,45},{rate,40},{spray,0.3f},{jitter,0.7f},{pa,12},{pb,7},{pc,-12},{shape,0.8f},{stereo,1},{dsend,0.3f} } },
        { "Stotterer", { {sizesync,1},{sizediv,2},{ratesync,1},{ratediv,2},{shape,0.1f},{offset,0.25f},{spray,0},{jitter,0},{stereo,0},{pb,0},{pc,0},{mix,0.85f} } },
        { "Rückwärts", { {size,450},{rate,8},{reverse,1},{offset,0.5f},{shape,0.4f},{tilt,0.5f},{dsend,0.35f},{mix,0.75f} } },
        { "Dur-Teppich", { {size,500},{rate,22},{chord,3},{pb,0},{pc,0},{spray,0.5f},{rsend,0.4f},{fx1type,5},{fx1c,0.2f} } },
        { "Moll-Nebel", { {size,700},{rate,14},{chord,8},{pb,0},{pc,0},{spray,0.7f},{rsend,0.6f},{fx1type,1},{fx1a,0.6f},{fx1mix,1} } },
        { "Bit-Regen", { {size,60},{rate,20},{jitter,0.9f},{spray,0.6f},{fx1type,7},{fx1a,0.6f},{fx1b,0.35f},{fx2type,3},{fx2a,0.45f},{chain,0.6f} } },
        { "Tonband-Geist", { {size,200},{rate,16},{quant,0},{pa,-0.15f},{pb,0.15f},{pc,0},{offset,1.2f},{fx1type,2},{fx1a,0.35f},{l1shape,5},{l1rate,1.5f},{l1tgt1,4},{l1amt1,0.3f},{dsend,0.4f} } },
        { "Tiefes Drone", { {size,900},{rate,12},{pa,-12},{pb,-5},{pc,0},{spray,0.8f},{feedback,0.6f},{fx1type,1},{fx1a,0.45f},{fx1mix,1},{rsend,0.5f},{l2rate,0.07f},{l2tgt1,15},{l2amt1,0.35f} } },
        { "Phasen-Schwarm", { {size,150},{rate,35},{spray,0.3f},{fx1type,6},{fx1a,0.25f},{fx1b,0.8f},{fx1c,0.6f},{fx1mix,1},{stereo,1} } },
        { "Akkord-Arp", { {ratesync,1},{ratediv,4},{sizesync,1},{sizediv,3},{jitter,0},{chord,7},{pb,0},{pc,0},{shape,0.7f},{tilt,-0.8f},{dsend,0.4f},{ddiv,5},{mix,0.8f} } },
        { "Wandernde Töne", { {size,180},{rate,14},{pa,0},{pb,5},{pc,10},{l1rate,0.11f},{l1tgt1,10},{l1amt1,0.9f},{l2shape,3},{l2rate,0.07f},{l2tgt1,11},{l2amt1,0.8f},{rsend,0.35f} } },
        { "Zerfall", { {size,120},{rate,18},{feedback,0.75f},{offset,0.6f},{pa,-12},{pb,0},{pc,0},{fx1type,2},{fx1a,0.3f},{fx1b,0.3f},{fx2type,8},{fx2mix,0.3f},{l3shape,4},{l3rate,3},{l3tgt1,7},{l3amt1,0.6f} } },
        { "Gate-Funken", { {ratesync,1},{ratediv,2},{size,35},{shape,0.2f},{spray,0.9f},{pa,0},{pb,12},{pc,12},{stereo,1},{dsend,0.5f},{ddiv,3} } },
    };
    return p;
}
} // namespace scherben
