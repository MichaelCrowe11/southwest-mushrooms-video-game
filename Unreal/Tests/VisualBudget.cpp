#include "../Source/SporeRun/WhisperArt.h"
#include <array>
#include <cstdio>
#include <string>
#include <string_view>

namespace {
constexpr int width = 64, height = 36;
using Image = std::array<std::string, height>;
using Baseline = std::array<std::string_view, height>;
#include "WhisperMasks.h"

struct View {
    double nearX, farX, centerY, topZ, cmPerPixel;
};
struct Point { double x, y; };

double edge(Point a, Point b, Point p) {
    return (b.x-a.x)*(p.y-a.y) - (b.y-a.y)*(p.x-a.x);
}

// Orthographic slice looking down +X. Select faces by centroid to isolate a
// landmark from walls behind it. Test both windings at each pixel center.
Image silhouette(const BasinArt::Model& mesh, View view) {
    Image image;
    image.fill(std::string(width, '.'));
    auto project = [&](BasinArt::V v) -> Point {
        return {width/2 + (v.y-view.centerY)/view.cmPerPixel,
                (view.topZ-v.z)/view.cmPerPixel};
    };
    for (size_t i=0; i<mesh.faces.size(); i+=3) {
        auto vert = [&](int offset) { return mesh.verts.at(mesh.faces.at(i+offset)).p; };
        auto u=vert(0), v=vert(1), w=vert(2);
        double x=(u.x+v.x+w.x)/3;
        if (x<view.nearX || x>view.farX) continue;
        Point a=project(u), b=project(v), c=project(w);
        if (std::abs(edge(a,b,c))<1e-9) continue;
        int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
        int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
        int x1=std::min(width,int(std::ceil(std::max({a.x,b.x,c.x}))));
        int y1=std::min(height,int(std::ceil(std::max({a.y,b.y,c.y}))));
        for (int row=y0; row<y1; ++row) for (int col=x0; col<x1; ++col) {
            Point p{col+.5,row+.5};
            double ab=edge(a,b,p), bc=edge(b,c,p), ca=edge(c,a,p);
            if ((ab>=0 && bc>=0 && ca>=0) || (ab<=0 && bc<=0 && ca<=0))
                image[row][col]='#';
        }
    }
    return image;
}

bool check(const char* name, const BasinArt::Model& mesh, size_t limit,
           View view, const Baseline& expected) {
    const size_t tris=mesh.faces.size()/3;
    auto image=silhouette(mesh,view);
    int changed=0;
    for (int y=0; y<height; ++y) {
        if (expected[y].size()!=width) return false;
        for (int x=0; x<width; ++x) changed+=image[y][x]!=expected[y][x];
    }
    std::printf("%s: %zu/%zu triangles, %d/%d pixels changed\n",
                name,tris,limit,changed,width*height);
    // Allow up to 0.5% drift at shared edges on different CPU architectures.
    if (changed>width*height/200) {
        for (const auto& row:image) std::printf("    \"%s\",\n",row.c_str());
        return false;
    }
    return tris>0 && tris<=limit;
}
}

int main() {
    constexpr double seconds=1.35;
    BasinArt::Landscape outside, vault, water;
    outside.basin();
    outside.lake(seconds);
    outside.flow(seconds);
    vault.grotto();
    vault.drift(seconds);
    water.flow(seconds);
    const bool exterior=check("Whisperfall",outside,375000,{4560,5900,-550,1180,35},falls);
    const bool interior=check("Grotto entrance",vault,262000,{65,1160,0,1020,30},entrance);
    const bool spray=check("Moving waterfall",water,5400,{4600,5600,-550,857,25},curtain);
    return exterior && interior && spray ? 0 : 1;
}
