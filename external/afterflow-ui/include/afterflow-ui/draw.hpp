// Afterflow UI - smooth shapes. MIT license, see LICENSE.
//
// Geometry Dash's draw node has no anti aliasing, so round corners look jagged and gradients made of
// slices show stripes. Everything here is one mesh with its own soft edge instead.
#pragma once

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace afui::draw {

using namespace cocos2d;

struct MeshVertex {
    CCPoint point;
    ccColor4F color;
};

using Mesh = std::vector<MeshVertex>;

// about one pixel, whatever the size of the window is
inline float edgeSoftness() {
    auto* view = CCDirector::get()->getOpenGLView();
    return view ? std::clamp(1.3f / std::max(view->getScaleY(), 0.1f), 0.2f, 1.2f) : 0.4f;
}

// the draw node has no call for a coloured mesh, but its vertex buffer is plain data
inline void addMesh(CCDrawNode* node, Mesh const& mesh) {
    if (!node || mesh.empty()) {
        return;
    }
    auto const start = node->m_nBufferCount;
    auto const needed = static_cast<unsigned int>(start) + static_cast<unsigned int>(mesh.size());
    while (node->m_uBufferCapacity < needed) {
        // drawing into a full buffer makes the node grow it, the segment itself is overwritten
        auto const capacity = node->m_uBufferCapacity;
        node->m_nBufferCount = static_cast<GLsizei>(capacity);
        node->drawSegment(CCPoint(0.f, 0.f), CCPoint(1.f, 0.f), 1.f, { 1.f, 1.f, 1.f, 1.f });
        node->m_nBufferCount = start;
        if (node->m_uBufferCapacity <= capacity) {
            return;
        }
    }
    if (!node->m_pBuffer) {
        return;
    }
    auto channel = [](float value) {
        return static_cast<GLubyte>(std::lround(std::clamp(value, 0.f, 1.f) * 255.f));
    };
    auto* out = node->m_pBuffer + start;
    for (auto const& vertex : mesh) {
        out->vertices.x = vertex.point.x;
        out->vertices.y = vertex.point.y;
        out->colors.r = channel(vertex.color.r);
        out->colors.g = channel(vertex.color.g);
        out->colors.b = channel(vertex.color.b);
        out->colors.a = channel(vertex.color.a);
        out->texCoords.u = 0.f;
        out->texCoords.v = 0.f;
        ++out;
    }
    node->m_nBufferCount = static_cast<GLsizei>(needed);
    node->m_bDirty = true;
}

// the outline of a rounded rectangle that can be asked for at any distance from its edge
struct Contour {
    struct Point {
        CCPoint corner;
        CCPoint outward;
        CCPoint normal;
    };

    std::vector<Point> points;
    CCPoint center;
    float radius = 0.f;

    Contour(CCRect const& rect, float cornerRadius, float reach = 0.f) {
        radius = std::clamp(cornerRadius, 0.f, std::min(rect.size.width, rect.size.height) * 0.5f);
        center = CCPoint(rect.getMidX(), rect.getMidY());
        int const steps = std::clamp(static_cast<int>(std::ceil(std::sqrt(radius + reach) * 2.2f)), 3, 20);
        constexpr float QUARTER = 1.57079632679489661923f;
        points.reserve(static_cast<size_t>(4 * (steps + 1)));
        for (int quarter = 0; quarter < 4; ++quarter) {
            float const sideX = quarter == 0 || quarter == 3 ? 1.f : -1.f;
            float const sideY = quarter < 2 ? 1.f : -1.f;
            CCPoint const corner(
                sideX > 0.f ? rect.getMaxX() - radius : rect.getMinX() + radius,
                sideY > 0.f ? rect.getMaxY() - radius : rect.getMinY() + radius
            );
            for (int step = 0; step <= steps; ++step) {
                float const angle = QUARTER * (static_cast<float>(quarter) + static_cast<float>(step) / static_cast<float>(steps));
                points.push_back({ corner, CCPoint(sideX, sideY), CCPoint(std::cos(angle), std::sin(angle)) });
            }
        }
    }

    CCPoint at(size_t index, float distance) const {
        auto const& point = points[index % points.size()];
        float const reach = radius + distance;
        // further inside than the corner is round, the outline is a plain rectangle
        auto const& direction = reach >= 0.f ? point.normal : point.outward;
        return CCPoint(point.corner.x + direction.x * reach, point.corner.y + direction.y * reach);
    }
};

template <class Color>
void addVertex(Mesh& mesh, CCPoint const& point, float opacity, Color const& colorAt) {
    ccColor4F color = colorAt(point);
    color.a *= opacity;
    mesh.push_back({ point, color });
}

// the strip between two distances from the edge, blending from one opacity to the other
template <class Color>
void addBand(Mesh& mesh, Contour const& contour, float outer, float outerOpacity, float inner, float innerOpacity, Color const& colorAt) {
    for (size_t index = 0; index < contour.points.size(); ++index) {
        CCPoint const a = contour.at(index, outer);
        CCPoint const b = contour.at(index + 1, outer);
        CCPoint const c = contour.at(index + 1, inner);
        CCPoint const d = contour.at(index, inner);
        addVertex(mesh, a, outerOpacity, colorAt);
        addVertex(mesh, b, outerOpacity, colorAt);
        addVertex(mesh, c, innerOpacity, colorAt);
        addVertex(mesh, a, outerOpacity, colorAt);
        addVertex(mesh, c, innerOpacity, colorAt);
        addVertex(mesh, d, innerOpacity, colorAt);
    }
}

template <class Color>
void addFill(Mesh& mesh, CCRect const& rect, float radius, Color const& colorAt, float softness = edgeSoftness()) {
    Contour const contour(rect, radius);
    float const soft = std::min(softness, std::min(rect.size.width, rect.size.height) * 0.9f) * 0.5f;
    for (size_t index = 0; index < contour.points.size(); ++index) {
        addVertex(mesh, contour.center, 1.f, colorAt);
        addVertex(mesh, contour.at(index, -soft), 1.f, colorAt);
        addVertex(mesh, contour.at(index + 1, -soft), 1.f, colorAt);
    }
    addBand(mesh, contour, soft, 0.f, -soft, 1.f, colorAt);
}

template <class Color>
void addStroke(Mesh& mesh, CCRect const& rect, float radius, float width, Color const& colorAt) {
    Contour const contour(rect, radius);
    float const soft = edgeSoftness() * 0.5f;
    float const half = std::max(width * 0.5f, soft);
    addBand(mesh, contour, half + soft, 0.f, half - soft, 1.f, colorAt);
    addBand(mesh, contour, half - soft, 1.f, soft - half, 1.f, colorAt);
    addBand(mesh, contour, soft - half, 1.f, -half - soft, 0.f, colorAt);
}

// a colour that runs from left to right across a span. it is linear, so blending it between
// the corner points of a triangle gives the exact colour everywhere in between
struct Sweep {
    ccColor3B from;
    ccColor3B to;
    float left;
    float width;
    float alpha;

    ccColor4F operator()(CCPoint const& point) const {
        float const t = std::clamp((point.x - left) / std::max(width, 0.01f), 0.f, 1.f);
        auto channel = [t](GLubyte a, GLubyte b) {
            return (static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t) / 255.f;
        };
        return { channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b), alpha };
    }
};

// light that leaves the edge of a rounded rectangle and fades out over the reach. the inset is
// how far it starts under the shape, so the two never show a gap between them
inline void softGlow(CCDrawNode* node, CCRect const& rect, float radius, float reach, ccColor3B from, ccColor3B to, float alpha, float inset = 4.f) {
    if (!node || reach <= 0.f || alpha <= 0.f) {
        return;
    }
    constexpr int LEVELS = 12;
    Sweep const sweep{ from, to, rect.getMinX() - reach, rect.size.width + reach * 2.f, alpha };
    Contour const contour(rect, radius, reach);
    auto fade = [](int level) {
        return std::pow(1.f - static_cast<float>(level) / static_cast<float>(LEVELS), 2.2f);
    };
    Mesh mesh;
    if (inset > 0.f) {
        addBand(mesh, contour, 0.f, 1.f, -inset, 1.f, sweep);
    }
    for (int level = 0; level < LEVELS; ++level) {
        float const step = reach / static_cast<float>(LEVELS);
        addBand(mesh, contour, step * static_cast<float>(level + 1), fade(level + 1), step * static_cast<float>(level), fade(level), sweep);
    }
    addMesh(node, mesh);
}

// a fine line that is brightest along its middle and fades out to the sides and past its ends
inline void addSoftLine(Mesh& mesh, CCPoint const& from, CCPoint const& to, float halfWidth, ccColor4F color) {
    float const dx = to.x - from.x;
    float const dy = to.y - from.y;
    float const length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.01f) {
        return;
    }
    CCPoint const along(dx / length * halfWidth, dy / length * halfWidth);
    ccColor4F const clear = { color.r, color.g, color.b, 0.f };
    for (float side : { -1.f, 1.f }) {
        CCPoint const out(-along.y * side, along.x * side);
        MeshVertex const start{ from, color };
        MeshVertex const end{ to, color };
        MeshVertex const startSide{ CCPoint(from.x + out.x, from.y + out.y), clear };
        MeshVertex const endSide{ CCPoint(to.x + out.x, to.y + out.y), clear };
        MeshVertex const startTip{ CCPoint(from.x - along.x, from.y - along.y), clear };
        MeshVertex const endTip{ CCPoint(to.x + along.x, to.y + along.y), clear };
        mesh.insert(mesh.end(), { start, end, startSide, end, endSide, startSide, start, startSide, startTip, end, endSide, endTip });
    }
}

// six arms that each carry a pair of twigs, like the snowflake sign
inline void addSnowflake(Mesh& mesh, CCPoint const& center, float reach, float angle, ccColor4F color) {
    constexpr float SIXTH = 1.04719755f;
    float const halfWidth = std::max(0.55f, reach * 0.12f);
    auto from = [](CCPoint const& origin, float direction, float distance) {
        return CCPoint(origin.x + std::cos(direction) * distance, origin.y + std::sin(direction) * distance);
    };
    for (int arm = 0; arm < 6; ++arm) {
        float const direction = angle + SIXTH * static_cast<float>(arm);
        // the arms start next to the middle: on top of each other they make a glaring dot
        addSoftLine(mesh, from(center, direction, halfWidth), from(center, direction, reach), halfWidth, color);
        CCPoint const fork = from(center, direction, reach * 0.52f);
        for (float side : { -1.f, 1.f }) {
            float const twig = direction + side * SIXTH * 0.85f;
            addSoftLine(mesh, from(fork, twig, halfWidth), from(fork, twig, reach * 0.36f), halfWidth * 0.85f, color);
        }
    }
}

// a filled rounded rectangle with an optional border
inline void roundedRect(CCDrawNode* node, CCRect const& rect, float radius, ccColor4F fill, ccColor4F border = {}, float borderWidth = 0.f) {
    if (rect.size.width <= 0.f || rect.size.height <= 0.f) {
        return;
    }
    Mesh mesh;
    if (fill.a > 0.f) {
        addFill(mesh, rect, radius, [&](CCPoint const&) { return fill; });
    }
    if (border.a > 0.f && borderWidth > 0.f) {
        addStroke(mesh, rect, radius, borderWidth, [&](CCPoint const&) { return border; });
    }
    addMesh(node, mesh);
}

// the same, but the fill runs from one color on the left to another on the right
inline void gradientRect(CCDrawNode* node, CCRect const& rect, float radius, ccColor3B from, ccColor3B to, float alpha = 1.f) {
    if (rect.size.width <= 0.f || rect.size.height <= 0.f || alpha <= 0.f) {
        return;
    }
    Mesh mesh;
    addFill(mesh, rect, radius, Sweep{ from, to, rect.getMinX(), rect.size.width, alpha });
    addMesh(node, mesh);
}

inline void gradientBorder(CCDrawNode* node, CCRect const& rect, float radius, float width, ccColor3B from, ccColor3B to, float alpha = 1.f) {
    Mesh mesh;
    addStroke(mesh, rect, radius, width, Sweep{ from, to, rect.getMinX(), rect.size.width, alpha });
    addMesh(node, mesh);
}

inline void disc(CCDrawNode* node, CCPoint const& center, float radius, ccColor4F fill, ccColor4F border = {}, float borderWidth = 0.f) {
    roundedRect(node, CCRect(center.x - radius, center.y - radius, radius * 2.f, radius * 2.f), radius, fill, border, borderWidth);
}

inline CCDrawNode* createNode() {
    auto* node = CCDrawNode::create();
    node->setBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA });
    return node;
}

}  // namespace afui::draw
