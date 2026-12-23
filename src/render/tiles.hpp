#pragma once
#include "render/gpu.hpp"
#include "render/pieces.hpp"
#include "render/tilemesh.hpp"
#include "render/view.hpp"

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
/// The land on the graphics card. Squares near the car are built in full on a worker thread as it approaches, squares
/// further out more simply, and the whole horizon once while loading. The picture never waits for any of it.
class Tiles {
public:
    struct Reach {
        float full = 230, mid = 850, far = 4200, close = 110;
    };
    explicit Tiles(const World& world);
    ~Tiles();
    Reach reach;
    /// Does a little loading and says how far along it is, 0..1. Call every frame until it returns 1.
    float load(V3 eye);
    /// Asks for what is needed around here and takes in what is ready, at most `uploads` squares.
    void update(V3 eye, V3 velocity, int uploads = 2);
    void drawClose(const View& v);
    /// `program` is in use, and is again afterwards. `depth` puts one to use that only finds out how far things are.
    void draw(const View& v, GLuint program, const std::function<void()>& depth);
    int triangles = 0, waiting = 0, hidden = 0; // hidden: pieces of land not drawn for standing behind others
    // Things in the squares that are loaded now, for the parts of the picture drawn elsewhere
    std::vector<const Lamp*> lamps;
    std::vector<const Person*> people;
    std::vector<V3> fires;
    std::vector<Signal> signals;

private:
    struct Built {
        int tile = 0;
        Detail detail{};
        std::vector<Packed> v, sv;
        std::vector<unsigned> i, si;
        std::vector<Lamp> lamps;
        std::vector<Person> people;
        std::vector<V3> fires;
        std::vector<Signal> signals;
        Pieces pieces;
        V3 mid;
        float r = 0;
    };
    /// What the card said about a piece lately. The answer comes a picture or two after the question.
    struct Seen {
        std::array<GLuint, 3> query{};
        std::array<bool, 3> asked{};
        bool behind = false; // nothing of it could be seen, last we heard
        int last = -9;       // the picture it was last in view
    };
    struct Resident {
        int tile = -1;
        Detail detail{};
        Mesh main, close;
        Pieces pieces;
        std::array<Seen, 4> seen;
        V3 mid;
        float r = 0;
        std::vector<Lamp> lamps;
        std::vector<Person> people;
        std::vector<V3> fires;
        std::vector<Signal> signals;
    };
    struct Block { // 5 by 5 squares of horizon in one mesh
        Mesh mesh;
        V3 mid;
        float r = 0;
        struct Part {
            int tile, first, count;
            V3 mid;
            float r;
        };
        std::vector<Part> parts;
    };
    struct BuiltBlock {
        std::vector<Packed> v;
        std::vector<unsigned> i;
        Block b;
    };
    struct Job {
        int tile;
        Detail detail;
        float rank;
    };
    const World& w;
    std::vector<std::unique_ptr<Resident>> live; // by tile
    std::vector<int> used;                       // tiles with something in `live`
    std::vector<Block> blocks;
    std::mutex m;
    std::condition_variable wake;
    std::vector<Job> jobs; // best last
    std::vector<Built> done;
    std::vector<BuiltBlock> doneBlocks;
    std::atomic<int> nextBlock{0};
    int blocksIn = 0, across, blockRow, busy = 0;
    bool stop = false;
    V3 askedAt{1e9f, 0, 0};
    float askWait = 0;
    std::vector<std::thread> crew;
    void work(bool stays);
    void horizon(int block);
    static Built make(const World& w, const Job& j);
    void take(Built&& b);
    void drop(int tile);
    void relist();
    float distance(int tile, V3 p) const;
    Prog boxes; // draws nothing, only asks
    int picture = 0;
    void forget(Resident& r);
};
