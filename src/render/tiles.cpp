#include "render/tiles.hpp"
namespace {
constexpr int kBlock = 5;
void bounds(const std::vector<Packed>& v, size_t from, V3& mid, float& r) {
    V3 lo{1e9f, 1e9f, 1e9f}, hi = lo * -1;
    for (size_t k = from; k < v.size(); ++k) {
        const V3 p = v[k].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    mid = (lo + hi) * .5f;
    r = len(hi - lo) * .5f;
}
} // namespace
Tiles::Tiles(const World& world)
    : w(world), live(size_t(world.tilesAcross() * world.tilesAcross())), across(world.tilesAcross()),
      blockRow((world.tilesAcross() + kBlock - 1) / kBlock) {
    // While loading, every core helps with the horizon; afterwards one quiet worker is plenty.
    const int hands = std::clamp(int(std::thread::hardware_concurrency()), 1, 8);
    for (int k = 0; k < hands; ++k)
        crew.emplace_back([this, k] { work(k == 0); });
}
Tiles::~Tiles() {
    {
        std::lock_guard<std::mutex> l(m);
        stop = true;
    }
    wake.notify_all();
    for (auto& t : crew)
        t.join();
}
void Tiles::work(bool stays) {
    for (int k; !stop && (k = nextBlock++) < blockRow * blockRow;)
        horizon(k);
    if (stays)
        SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW); // from here on the driving comes first
    while (stays) {
        Job j;
        {
            std::unique_lock<std::mutex> l(m);
            wake.wait(l, [&] { return stop || (!jobs.empty() && done.size() < 6); });
            if (stop)
                return;
            j = jobs.back();
            jobs.pop_back();
            busy = 1;
        }
        Built b = make(w, j);
        std::lock_guard<std::mutex> l(m);
        done.push_back(std::move(b));
        busy = 0;
    }
}
void Tiles::horizon(int k) {
    BuiltBlock out;
    const int bx = k % blockRow, bz = k / blockRow;
    for (int tz = bz * kBlock; tz < std::min((bz + 1) * kBlock, across); ++tz)
        for (int tx = bx * kBlock; tx < std::min((bx + 1) * kBlock, across); ++tx) {
            const TileMesh t = buildTile(w, tx, tz, Detail::Far);
            const std::vector<Packed> v = pack(t.main.v);
            const unsigned base = unsigned(out.v.size());
            Block::Part p{tz * across + tx, int(out.i.size()), int(t.main.i.size()), {}, 0};
            bounds(v, 0, p.mid, p.r);
            out.v.insert(out.v.end(), v.begin(), v.end());
            for (unsigned i : t.main.i)
                out.i.push_back(base + i);
            out.b.parts.push_back(p);
        }
    bounds(out.v, 0, out.b.mid, out.b.r);
    std::lock_guard<std::mutex> l(m);
    doneBlocks.push_back(std::move(out));
}
Tiles::Built Tiles::make(const World& w, const Job& j) {
    TileMesh t = buildTile(w, j.tile % w.tilesAcross(), j.tile / w.tilesAcross(), j.detail);
    Built b;
    b.tile = j.tile;
    b.detail = j.detail;
    b.v = pack(t.main.v);
    b.i = std::move(t.main.i);
    b.sv = pack(t.close.v);
    b.si = std::move(t.close.i);
    b.lamps = std::move(t.lamps);
    b.people = std::move(t.people);
    b.fires = std::move(t.fires);
    b.signals = std::move(t.signals);
    bounds(b.v, 0, b.mid, b.r);
    b.pieces = cut(b.v, b.i);
    return b;
}
float Tiles::distance(int tile, V3 p) const { // from a point to the square's nearest edge
    const float x0 = float(tile % across) * World::kTile - World::kReach,
                z0 = float(tile / across) * World::kTile - World::kReach;
    const float dx = std::max({x0 - p.x, 0.f, p.x - x0 - World::kTile}),
                dz = std::max({z0 - p.z, 0.f, p.z - z0 - World::kTile});
    return std::hypot(dx, dz);
}
float Tiles::load(V3 eye) {
    std::vector<BuiltBlock> in;
    {
        std::lock_guard<std::mutex> l(m);
        const size_t n = std::min<size_t>(doneBlocks.size(), 6);
        std::move(doneBlocks.end() - long(n), doneBlocks.end(), std::back_inserter(in));
        doneBlocks.resize(doneBlocks.size() - n);
    }
    for (BuiltBlock& b : in) {
        b.b.mesh = uploadPacked(b.v, b.i);
        blocks.push_back(std::move(b.b));
        ++blocksIn;
    }
    const float horizonDone = float(blocksIn) / float(blockRow * blockRow);
    if (horizonDone < 1)
        return horizonDone * .5f;
    update(eye, {}, 8);
    return waiting ? .5f + .5f * std::min(.98f, float(used.size()) / float(used.size() + size_t(waiting))) : 1.f;
}
void Tiles::update(V3 eye, V3 velocity, int uploads) {
    // Ask from a little ahead of the car, so that what it is driving into comes first
    const V3 from = eye + velocity * 1.5f;
    if (len(from - askedAt) > 25) {
        askedAt = from;
        std::vector<Job> ask;
        const int cx = w.tileOf(from.x), cz = w.tileOf(from.z), n = int(reach.mid / World::kTile) + 1;
        for (int z = std::max(0, cz - n); z <= std::min(across - 1, cz + n); ++z)
            for (int x = std::max(0, cx - n); x <= std::min(across - 1, cx + n); ++x) {
                const int t = z * across + x;
                const float d = distance(t, from);
                if (d > reach.mid)
                    continue;
                const Resident* r = live[size_t(t)].get();
                // A square keeps its detail until it is clearly outside, so driving along an edge does not flicker
                const Detail want =
                    d < reach.full + (r && r->detail == Detail::Full ? 60 : 0) ? Detail::Full : Detail::Mid;
                if (!r || r->detail != want)
                    ask.push_back({t, want, d + (want == Detail::Mid && r ? 500 : 0)});
            }
        std::sort(ask.begin(), ask.end(), [](const Job& a, const Job& b) { return a.rank > b.rank; });
        {
            std::lock_guard<std::mutex> l(m);
            jobs = std::move(ask);
        }
        wake.notify_one();
        for (size_t k = 0; k < used.size();)
            if (distance(used[k], from) > reach.mid + 150)
                drop(used[k]);
            else
                ++k;
    }
    std::vector<Built> in;
    {
        std::lock_guard<std::mutex> l(m);
        const size_t n = std::min(done.size(), size_t(uploads));
        std::move(done.begin(), done.begin() + long(n), std::back_inserter(in));
        done.erase(done.begin(), done.begin() + long(n));
        waiting = int(jobs.size() + done.size()) + busy;
    }
    if (in.empty())
        return;
    wake.notify_one();
    for (Built& b : in)
        take(std::move(b));
    relist();
}
void Tiles::drop(int tile) {
    Resident& r = *live[size_t(tile)];
    forget(r);
    live[size_t(tile)].reset();
    used.erase(std::find(used.begin(), used.end(), tile));
    relist();
}
void Tiles::take(Built&& b) {
    auto& slot = live[size_t(b.tile)];
    if (slot) {
        forget(*slot);
    } else {
        slot = std::make_unique<Resident>();
        used.push_back(b.tile);
    }
    slot->tile = b.tile;
    slot->detail = b.detail;
    slot->main = uploadPacked(b.v, b.i);
    if (!b.si.empty())
        slot->close = uploadPacked(b.sv, b.si);
    slot->pieces = b.pieces;
    slot->mid = b.mid;
    slot->r = b.r;
    slot->lamps = std::move(b.lamps);
    slot->people = std::move(b.people);
    slot->fires = std::move(b.fires);
    slot->signals = std::move(b.signals);
}
void Tiles::forget(Resident& r) {
    release(r.main);
    release(r.close);
    for (Seen& s : r.seen) {
        if (s.query[0])
            glDeleteQueries(GLsizei(s.query.size()), s.query.data());
        s = {};
    }
}
void Tiles::relist() {
    lamps.clear();
    people.clear();
    fires.clear();
    signals.clear();
    for (int t : used) {
        const Resident& r = *live[size_t(t)];
        for (const Lamp& l : r.lamps)
            lamps.push_back(&l);
        for (const Person& p : r.people)
            people.push_back(&p);
        fires.insert(fires.end(), r.fires.begin(), r.fires.end());
        signals.insert(signals.end(), r.signals.begin(), r.signals.end());
    }
}
void Tiles::drawClose(const View& v) {
    for (int t : used) {
        const Resident& r = *live[size_t(t)];
        if (!r.close.n || distance(t, v.eye) > reach.close || !v.sees(r.mid, r.r))
            continue;
        glBindVertexArray(r.close.vao);
        glDrawElements(GL_TRIANGLES, r.close.n, GL_UNSIGNED_INT, nullptr);
        triangles += r.close.n / 3;
    }
}
void Tiles::draw(const View& v, GLuint program_, const std::function<void()>& depth) {
    struct Item {
        float d;
        Resident* r;
        size_t n;
    };
    static std::vector<Item> order, ask;
    order.clear();
    ask.clear();
    if (!boxes.id)
        boxes.id = program("#version 330 core\nlayout(location=0) in vec3 aP; uniform mat4 uVP; void main() { "
                           "gl_Position = uVP * vec4(aP, 1.0); }",
                           "#version 330 core\nvoid main() {}");
    ++picture;
    for (int t : used) {
        Resident& r = *live[size_t(t)];
        if (!v.sees(r.mid, r.r))
            continue;
        for (size_t n = 0; n < 4; ++n)
            if (const Piece& p = r.pieces[n]; p.count && v.sees(p.mid(), p.r()))
                order.push_back({p.gap(v.eye), &r, n});
    }
    // Near pieces first, so the graphics card skips what they hide
    std::sort(order.begin(), order.end(), [](const Item& a, const Item& b) { return a.d < b.d; });
    auto land = [&](const Item& q) {
        const Piece& p = q.r->pieces[q.n];
        glBindVertexArray(q.r->main.vao);
        glDrawElements(GL_TRIANGLES, p.count, GL_UNSIGNED_INT, reinterpret_cast<void*>(size_t(p.first) * 4));
        triangles += p.count / 3;
    };
    const size_t slot = size_t(picture % 3);
    for (const Item& q : order) {
        Seen& s = q.r->seen[q.n];
        if (s.asked[slot]) { // asked three pictures ago
            GLuint there = 0, any = 1;
            glGetQueryObjectuiv(s.query[slot], GL_QUERY_RESULT_AVAILABLE, &there);
            if (there)
                glGetQueryObjectuiv(s.query[slot], GL_QUERY_RESULT, &any);
            s.behind = !any;
            s.asked[slot] = false;
        }
        if (q.d < 4 || picture - s.last > 1) // standing in it, or it has only just come into view
            s.behind = false;
        s.last = picture;
        // Everything out of sight is asked about every time; the rest now and then, in turns
        if (q.d >= 4 && (s.behind || (picture + q.r->tile * 3 + int(q.n) * 2) % 8 == 0))
            ask.push_back(q);
    }
    // Working out a colour is what costs time. The land nearby is drawn once without any, so that afterwards only the
    // front-most of it is coloured in.
    constexpr float kFirst = 60;
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    depth();
    for (const Item& q : order)
        if (q.d < kFirst && !q.r->seen[q.n].behind)
            land(q);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(program_);
    for (const Item& q : order)
        if (!q.r->seen[q.n].behind)
            land(q);
    hidden = 0;
    if (!ask.empty()) {
        glUseProgram(boxes.id);
        glUniformMatrix4fv(boxes["uVP"], 1, GL_FALSE, v.vp.m);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        for (const Item& q : ask) {
            Seen& s = q.r->seen[q.n];
            const Piece& p = q.r->pieces[q.n];
            if (!s.query[0])
                glGenQueries(GLsizei(s.query.size()), s.query.data());
            glBindVertexArray(q.r->main.vao);
            glBeginQuery(GL_ANY_SAMPLES_PASSED, s.query[slot]);
            glDrawElements(GL_TRIANGLES, p.boxCount, GL_UNSIGNED_INT, reinterpret_cast<void*>(size_t(p.boxFirst) * 4));
            glEndQuery(GL_ANY_SAMPLES_PASSED);
            s.asked[slot] = true;
        }
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
        glUseProgram(program_);
        // The card itself draws those whose boxes turned out to be in sight after all, in this same picture, so nothing
        // ever appears late when you come round a corner
        for (const Item& q : ask)
            if (Seen& s = q.r->seen[q.n]; s.behind) {
                const int before = triangles;
                glBeginConditionalRender(s.query[slot], GL_QUERY_NO_WAIT);
                land(q);
                glEndConditionalRender();
                triangles = before;
                ++hidden;
            }
    }
    for (const Block& b : blocks) {
        if (len(b.mid - v.eye) - b.r > reach.far || !v.sees(b.mid, b.r))
            continue;
        glBindVertexArray(b.mesh.vao);
        int first = -1, count = 0;
        auto flush = [&] {
            if (count)
                glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, reinterpret_cast<void*>(size_t(first) * 4));
            triangles += count / 3;
            count = 0;
        };
        for (const Block::Part& p : b.parts) {
            if (live[size_t(p.tile)] || !v.sees(p.mid, p.r)) {
                flush();
                continue;
            }
            if (!count)
                first = p.first;
            count += p.count;
        }
        flush();
    }
}
