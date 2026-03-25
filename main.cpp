#include <bits/stdc++.h>
using namespace std;

struct Pos {
    int x, y;
};

enum Dir { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };

struct Snake {
    int id = -1;
    bool mine = false;
    vector<Pos> body;
    Dir dir = UP;
};

struct SimSnake {
    vector<Pos> body;
    Dir dir = UP;
};

static const array<Dir, 4> ALL_DIRS = {LEFT, RIGHT, UP, DOWN};
static const int INF = 1e9;

static inline Pos delta(Dir d) {
    switch (d) {
        case UP: return {0, -1};
        case DOWN: return {0, 1};
        case LEFT: return {-1, 0};
        default: return {1, 0};
    }
}

static inline string dirToString(Dir d) {
    switch (d) {
        case UP: return "UP";
        case DOWN: return "DOWN";
        case LEFT: return "LEFT";
        default: return "RIGHT";
    }
}

static inline Dir opposite(Dir d) {
    switch (d) {
        case UP: return DOWN;
        case DOWN: return UP;
        case LEFT: return RIGHT;
        default: return LEFT;
    }
}

static inline bool inside(int w, int h, const Pos& p) {
    return p.x >= 0 && p.x < w && p.y >= 0 && p.y < h;
}

static inline int cellId(int w, int x, int y) {
    return y * w + x;
}

static inline int cellId(int w, const Pos& p) {
    return p.y * w + p.x;
}

static vector<Pos> parseBody(const string& s) {
    vector<Pos> body;
    int i = 0, n = (int)s.size();

    while (i < n) {
        int sign = 1, x = 0, y = 0;

        if (s[i] == '-') { sign = -1; i++; }
        while (i < n && isdigit((unsigned char)s[i])) x = x * 10 + (s[i++] - '0');
        x *= sign;

        if (i < n && s[i] == ',') i++;

        sign = 1;
        if (i < n && s[i] == '-') { sign = -1; i++; }
        while (i < n && isdigit((unsigned char)s[i])) y = y * 10 + (s[i++] - '0');
        y *= sign;

        body.push_back({x, y});
        if (i < n && s[i] == ':') i++;
    }

    return body;
}

static Dir inferDirFromBody(const vector<Pos>& body, Dir fallback) {
    if (body.size() < 2) return fallback;

    int dx = body[0].x - body[1].x;
    int dy = body[0].y - body[1].y;

    if (dx == 1 && dy == 0) return RIGHT;
    if (dx == -1 && dy == 0) return LEFT;
    if (dx == 0 && dy == 1) return DOWN;
    if (dx == 0 && dy == -1) return UP;

    return fallback;
}

static int manhattan(const Pos& a, const Pos& b) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

static bool ontoOwnTailSafe(const vector<Pos>& body, const Pos& nh, const vector<unsigned char>& energyGrid, int w) {
    if (body.empty()) return false;
    const Pos& tail = body.back();
    return nh.x == tail.x && nh.y == tail.y && energyGrid[cellId(w, nh)] == 0;
}

static bool isLegalMove(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const SimSnake& s,
    Dir d
) {
    if (s.body.empty()) return false;
    if (d == opposite(s.dir)) return false;

    Pos nh{s.body[0].x + delta(d).x, s.body[0].y + delta(d).y};
    if (!inside(width, height, nh)) return false;
    if (grid[nh.y][nh.x] == '#') return false;

    int id = cellId(width, nh);
    if (occ[id] > 0 && !ontoOwnTailSafe(s.body, nh, energyGrid, width)) return false;

    return true;
}

static SimSnake simulateSelfMove(
    int width,
    const vector<unsigned char>& energyGrid,
    const SimSnake& s,
    Dir d,
    vector<int>& occ2,
    vector<unsigned char>& energy2,
    bool& ate
) {
    SimSnake ns = s;
    ns.dir = d;

    Pos nh{s.body[0].x + delta(d).x, s.body[0].y + delta(d).y};
    ate = energy2[cellId(width, nh)] != 0;

    for (const Pos& p : s.body) occ2[cellId(width, p)]--;

    ns.body.clear();
    ns.body.push_back(nh);
    for (int i = 1; i < (int)s.body.size(); ++i) ns.body.push_back(s.body[i - 1]);
    if (ate) ns.body.push_back(s.body.back());

    for (const Pos& p : ns.body) occ2[cellId(width, p)]++;

    if (ate) energy2[cellId(width, nh)] = 0;

    return ns;
}

static bool hasSupportApprox(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Pos>& oldBody,
    const vector<Pos>& newBody,
    const Pos& eatenCell,
    bool ate
) {
    for (const Pos& p : newBody) {
        Pos below{p.x, p.y + 1};
        if (!inside(width, height, below)) continue;

        if (grid[below.y][below.x] == '#') return true;

        int bid = cellId(width, below);

        if (energyGrid[bid]) {
            if (!(ate && below.x == eatenCell.x && below.y == eatenCell.y)) return true;
        }

        bool onNewBody = false;
        for (const Pos& q : newBody) {
            if (q.x == below.x && q.y == below.y) {
                onNewBody = true;
                break;
            }
        }
        if (onNewBody) return true;

        int occBase = occ[bid];
        for (const Pos& q : oldBody) {
            if (q.x == below.x && q.y == below.y) {
                occBase--;
                break;
            }
        }
        if (occBase > 0) return true;
    }
    return false;
}

static int countFreeNeighbors(
    int width,
    int height,
    const vector<string>& grid,
    const vector<int>& occ,
    const vector<unsigned char>& reservedHeads,
    const Pos& p
) {
    int c = 0;
    for (Dir d : ALL_DIRS) {
        Pos np{p.x + delta(d).x, p.y + delta(d).y};
        if (!inside(width, height, np)) continue;
        int id = cellId(width, np);
        if (grid[np.y][np.x] == '#') continue;
        if (occ[id] > 0) continue;
        if (reservedHeads[id]) continue;
        c++;
    }
    return c;
}

static int floodFillSpace(
    int width,
    int height,
    const vector<string>& grid,
    const vector<int>& occ,
    const vector<unsigned char>& reservedHeads,
    const Pos& start,
    int limit
) {
    if (!inside(width, height, start)) return 0;
    int sid = cellId(width, start);
    if (grid[start.y][start.x] == '#') return 0;
    if (occ[sid] > 0) return 0;
    if (reservedHeads[sid]) return 0;

    vector<unsigned char> vis(width * height, 0);
    queue<Pos> q;
    q.push(start);
    vis[sid] = 1;

    int count = 0;
    while (!q.empty() && count < limit) {
        Pos p = q.front();
        q.pop();
        count++;

        for (Dir d : ALL_DIRS) {
            Pos np{p.x + delta(d).x, p.y + delta(d).y};
            if (!inside(width, height, np)) continue;
            int id = cellId(width, np);
            if (vis[id]) continue;
            if (grid[np.y][np.x] == '#') continue;
            if (occ[id] > 0) continue;
            if (reservedHeads[id]) continue;
            vis[id] = 1;
            q.push(np);
        }
    }

    return count;
}

static vector<Pos> listEnergies(const vector<unsigned char>& energyGrid, int width, int height) {
    vector<Pos> out;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (energyGrid[cellId(width, x, y)]) out.push_back({x, y});
        }
    }
    return out;
}

static vector<int> bfsFromHead(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const Snake& s
) {
    vector<int> dist(width * height, INF);
    if (s.body.empty()) return dist;

    Pos start = s.body[0];
    queue<Pos> q;
    dist[cellId(width, start)] = 0;
    q.push(start);

    while (!q.empty()) {
        Pos p = q.front();
        q.pop();
        int base = dist[cellId(width, p)];

        for (Dir d : ALL_DIRS) {
            if (p.x == start.x && p.y == start.y && d == opposite(s.dir)) continue;

            Pos np{p.x + delta(d).x, p.y + delta(d).y};
            if (!inside(width, height, np)) continue;
            int id = cellId(width, np);
            if (grid[np.y][np.x] == '#') continue;
            if (occ[id] > 0 && !ontoOwnTailSafe(s.body, np, energyGrid, width)) continue;
            if (dist[id] <= base + 1) continue;
            dist[id] = base + 1;
            q.push(np);
        }
    }

    return dist;
}

static int nearestEnemyHeadDist(const vector<Snake>& snakes, const Pos& p) {
    int best = INT_MAX;
    for (const Snake& s : snakes) {
        if (s.mine || s.body.empty()) continue;
        best = min(best, manhattan(s.body[0], p));
    }
    return best == INT_MAX ? 99 : best;
}

static vector<Pos> assignTargets(
    int width,
    int height,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& snakes,
    const vector<Snake>& mySnakes
) {
    vector<Pos> energies = listEnergies(energyGrid, width, height);
    vector<Pos> assigned(mySnakes.size(), {-1, -1});
    if (energies.empty()) return assigned;

    vector<vector<int>> myDists(mySnakes.size());
    for (int i = 0; i < (int)mySnakes.size(); ++i) {
        myDists[i] = bfsFromHead(width, height, vector<string>(height), energyGrid, occ, mySnakes[i]);
    }

    vector<int> used(energies.size(), 0);
    vector<int> order(mySnakes.size());
    for (int i = 0; i < (int)mySnakes.size(); ++i) order[i] = i;

    sort(order.begin(), order.end(), [&](int a, int b) {
        return mySnakes[a].body.size() > mySnakes[b].body.size();
    });

    for (int idx : order) {
        int bestScore = INF;
        int bestJ = -1;

        for (int j = 0; j < (int)energies.size(); ++j) {
            const Pos& e = energies[j];
            int myDist = manhattan(mySnakes[idx].body[0], e);

            int enemyDist = INF;
            for (const Snake& s : snakes) {
                if (s.mine || s.body.empty()) continue;
                enemyDist = min(enemyDist, manhattan(s.body[0], e));
            }

            int score = myDist * 10 + used[j] * 24;
            if (enemyDist < myDist) score += 55;
            else if (enemyDist == myDist) score += 20;

            if (score < bestScore) {
                bestScore = score;
                bestJ = j;
            }
        }

        if (bestJ != -1) {
            assigned[idx] = energies[bestJ];
            used[bestJ]++;
        }
    }

    return assigned;
}

static int evalSnakeState(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& snakes,
    const SimSnake& s,
    const vector<unsigned char>& reservedHeads,
    const Pos& target
) {
    if (s.body.empty()) return -100000000;

    const Pos& h = s.body[0];
    int score = 0;

    int freeN = countFreeNeighbors(width, height, grid, occ, reservedHeads, h);
    score += freeN * 150;

    int area = floodFillSpace(width, height, grid, occ, reservedHeads, h, 56);
    score += area * 18;

    if (target.x != -1) {
        score -= manhattan(h, target) * 160;
    } else {
        vector<Pos> energies = listEnergies(energyGrid, width, height);
        int best = INF;
        for (const Pos& e : energies) best = min(best, manhattan(h, e));
        if (best < INF) score -= best * 80;
        else score -= 3000;
    }

    int enemyDist = nearestEnemyHeadDist(snakes, h);
    if (enemyDist == 0) score -= 8000;
    else if (enemyDist == 1) score -= 2200;
    else if (enemyDist >= 3) score += 80;

    if (h.x == 0 || h.x == width - 1) score -= 40;
    if (h.y == 0 || h.y == height - 1) score -= 80;

    score += (int)s.body.size() * 24;
    return score;
}

static int lookaheadScore(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& snakes,
    const SimSnake& s,
    int depth,
    const vector<unsigned char>& reservedHeads,
    const Pos& target
) {
    if (depth == 0) {
        return evalSnakeState(width, height, grid, energyGrid, occ, snakes, s, reservedHeads, target);
    }

    vector<pair<int, Dir>> ordered;
    for (Dir d : ALL_DIRS) {
        if (!isLegalMove(width, height, grid, energyGrid, occ, s, d)) continue;
        Pos nh{s.body[0].x + delta(d).x, s.body[0].y + delta(d).y};
        int heuristic = 0;
        if (inside(width, height, nh) && energyGrid[cellId(width, nh)]) heuristic += 5000;
        if (target.x != -1) heuristic -= manhattan(nh, target) * 100;
        ordered.push_back({heuristic, d});
    }
    sort(ordered.begin(), ordered.end(), greater<pair<int, Dir>>());

    int best = -100000000;
    int tried = 0;

    for (auto& pr : ordered) {
        Dir d = pr.second;
        vector<int> occ2 = occ;
        vector<unsigned char> energy2 = energyGrid;
        bool ate = false;
        SimSnake ns = simulateSelfMove(width, energyGrid, s, d, occ2, energy2, ate);

        int sc = 0;

        if (!hasSupportApprox(width, height, grid, energyGrid, occ, s.body, ns.body, ns.body[0], ate)) {
            sc -= 2600;
        } else {
            sc += 700;
        }

        if (ate) sc += 13000;

        int legalNext = 0;
        for (Dir d2 : ALL_DIRS) {
            if (isLegalMove(width, height, grid, energy2, occ2, ns, d2)) legalNext++;
        }

        if (legalNext == 0) sc -= 18000;
        else if (legalNext == 1) sc -= 3500;
        else sc += legalNext * 220;

        sc += evalSnakeState(width, height, grid, energy2, occ2, snakes, ns, reservedHeads, target);

        int fut = lookaheadScore(width, height, grid, energy2, occ2, snakes, ns, depth - 1, reservedHeads, target);
        sc += fut / 2;

        best = max(best, sc);

        tried++;
        if (tried >= 3) break;
    }

    return best;
}

static vector<Dir> candidateDirsForSnake(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& snakes,
    const Snake& s,
    const Pos& target
) {
    vector<pair<int, Dir>> cand;
    vector<unsigned char> noReserved(width * height, 0);
    SimSnake base{s.body, s.dir};

    int legalCount = 0;
    for (Dir d : ALL_DIRS) {
        if (isLegalMove(width, height, grid, energyGrid, occ, base, d)) legalCount++;
    }

    for (Dir d : ALL_DIRS) {
        if (!isLegalMove(width, height, grid, energyGrid, occ, base, d)) continue;

        vector<int> occ2 = occ;
        vector<unsigned char> energy2 = energyGrid;
        bool ate = false;
        SimSnake ns = simulateSelfMove(width, energyGrid, base, d, occ2, energy2, ate);

        int sc = 0;
        if (ate) sc += 15000;
        if (target.x != -1) {
            int oldDist = manhattan(base.body[0], target);
            int newDist = manhattan(ns.body[0], target);
            sc += (oldDist - newDist) * 900;
        }
        if (d == s.dir) sc += 40;
        if ((d == LEFT || d == RIGHT) && !ate) sc += 60;
        if (d == UP && !ate) sc -= 80;

        sc += lookaheadScore(width, height, grid, energy2, occ2, snakes, ns, 2, noReserved, target);
        cand.push_back({sc, d});
    }

    sort(cand.begin(), cand.end(), greater<pair<int, Dir>>());

    vector<Dir> out;
    int keep = (legalCount <= 2 ? 3 : 2);
    for (auto& it : cand) {
        out.push_back(it.second);
        if ((int)out.size() == keep) break;
    }

    if (out.empty()) out.push_back(s.dir);
    return out;
}

static bool simulateTeamCombo(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& team,
    const vector<Dir>& dirs,
    vector<SimSnake>& outTeam,
    vector<int>& occAfter,
    vector<unsigned char>& energyAfter,
    vector<unsigned char>& reservedHeads,
    vector<unsigned char>& ateNow
) {
    int n = (int)team.size();
    outTeam.assign(n, {});
    occAfter = occ;
    energyAfter = energyGrid;
    reservedHeads.assign(width * height, 0);
    ateNow.assign(n, 0);

    vector<Pos> newHeads(n);

    for (const Snake& s : team) {
        for (const Pos& p : s.body) {
            if (inside(width, height, p)) occAfter[cellId(width, p)]--;
        }
    }

    for (int i = 0; i < n; ++i) {
        const Snake& s = team[i];
        Dir d = dirs[i];

        if (d == opposite(s.dir)) return false;

        Pos nh{s.body[0].x + delta(d).x, s.body[0].y + delta(d).y};
        if (!inside(width, height, nh)) return false;
        if (grid[nh.y][nh.x] == '#') return false;

        newHeads[i] = nh;
    }

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (newHeads[i].x == newHeads[j].x && newHeads[i].y == newHeads[j].y) return false;
        }
    }

    for (int i = 0; i < n; ++i) {
        const Snake& s = team[i];
        const Pos& nh = newHeads[i];

        bool safeOwnTail = ontoOwnTailSafe(s.body, nh, energyAfter, width);
        if (occAfter[cellId(width, nh)] > 0 && !safeOwnTail) return false;
    }

    for (int i = 0; i < n; ++i) {
        const Snake& s = team[i];
        Dir d = dirs[i];
        const Pos& nh = newHeads[i];

        ateNow[i] = (unsigned char)(energyAfter[cellId(width, nh)] != 0);

        SimSnake ns;
        ns.dir = d;
        ns.body.reserve(s.body.size() + (ateNow[i] ? 1 : 0));
        ns.body.push_back(nh);
        for (int k = 1; k < (int)s.body.size(); ++k) ns.body.push_back(s.body[k - 1]);
        if (ateNow[i]) ns.body.push_back(s.body.back());

        outTeam[i] = ns;
    }

    for (int i = 0; i < n; ++i) {
        for (const Pos& p : outTeam[i].body) {
            if (inside(width, height, p)) occAfter[cellId(width, p)]++;
        }
        reservedHeads[cellId(width, outTeam[i].body[0])] = 1;
    }

    for (int i = 0; i < n; ++i) {
        if (ateNow[i]) {
            energyAfter[cellId(width, outTeam[i].body[0])] = 0;
        }
    }

    return true;
}

static unordered_map<int, Dir> chooseActions(
    int width,
    int height,
    const vector<string>& grid,
    const vector<unsigned char>& energyGrid,
    const vector<int>& occ,
    const vector<Snake>& snakes
) {
    vector<Snake> team;
    for (const Snake& s : snakes) {
        if (s.mine && !s.body.empty()) team.push_back(s);
    }

    vector<Pos> targets = assignTargets(width, height, energyGrid, occ, snakes, team);

    vector<int> legalCount(team.size(), 0);
    for (int i = 0; i < (int)team.size(); ++i) {
        SimSnake sim{team[i].body, team[i].dir};
        for (Dir d : ALL_DIRS) {
            if (isLegalMove(width, height, grid, energyGrid, occ, sim, d)) legalCount[i]++;
        }
    }

    vector<int> order(team.size());
    for (int i = 0; i < (int)team.size(); ++i) order[i] = i;
    sort(order.begin(), order.end(), [&](int a, int b) {
        if (legalCount[a] != legalCount[b]) return legalCount[a] < legalCount[b];
        return team[a].body.size() > team[b].body.size();
    });

    vector<vector<Dir>> cands(team.size());
    for (int idx : order) {
        cands[idx] = candidateDirsForSnake(width, height, grid, energyGrid, occ, snakes, team[idx], targets[idx]);
    }

    unordered_map<int, Dir> best;
    int bestScore = -1000000000;
    vector<Dir> cur(team.size(), UP);

    function<void(int)> dfs = [&](int at) {
        if (at == (int)order.size()) {
            vector<SimSnake> teamAfter;
            vector<int> occAfter;
            vector<unsigned char> energyAfter;
            vector<unsigned char> reserved;
            vector<unsigned char> ateNow;

            if (!simulateTeamCombo(width, height, grid, energyGrid, occ, team, cur,
                                   teamAfter, occAfter, energyAfter, reserved, ateNow)) {
                return;
            }

            int score = 0;

            for (int i = 0; i < (int)team.size(); ++i) {
                int sc = evalSnakeState(width, height, grid, energyAfter, occAfter, snakes, teamAfter[i], reserved, targets[i]);

                if (ateNow[i]) sc += 15000;

                int legalNext = 0;
                for (Dir d2 : ALL_DIRS) {
                    if (isLegalMove(width, height, grid, energyAfter, occAfter, teamAfter[i], d2)) legalNext++;
                }

                if (legalNext == 0) sc -= 20000;
                else if (legalNext == 1) sc -= 4000;
                else sc += legalNext * 260;

                int future = lookaheadScore(width, height, grid, energyAfter, occAfter, snakes, teamAfter[i], 1, reserved, targets[i]);
                sc += future / 2;

                int allyDist = 99;
                for (int j = 0; j < (int)team.size(); ++j) {
                    if (i == j) continue;
                    allyDist = min(allyDist, manhattan(teamAfter[i].body[0], teamAfter[j].body[0]));
                }

                if (allyDist == 1) sc -= 700;
                else if (allyDist >= 3) sc += 100;

                score += sc;
            }

            if (score > bestScore) {
                bestScore = score;
                best.clear();
                for (int i = 0; i < (int)team.size(); ++i) best[team[i].id] = cur[i];
            }
            return;
        }

        int idx = order[at];
        for (Dir d : cands[idx]) {
            cur[idx] = d;
            dfs(at + 1);
        }
    };

    dfs(0);

    if (best.empty()) {
        for (const Snake& s : team) best[s.id] = s.dir;
    }

    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int my_id;
    cin >> my_id;
    cin.ignore();

    int width;
    cin >> width;
    cin.ignore();

    int height;
    cin >> height;
    cin.ignore();

    vector<string> grid(height);
    for (int i = 0; i < height; i++) {
        getline(cin, grid[i]);
    }

    int snakebots_per_player;
    cin >> snakebots_per_player;
    cin.ignore();

    unordered_set<int> mySnakeIds;
    unordered_set<int> oppSnakeIds;

    for (int i = 0; i < snakebots_per_player; i++) {
        int id;
        cin >> id;
        cin.ignore();
        mySnakeIds.insert(id);
    }

    for (int i = 0; i < snakebots_per_player; i++) {
        int id;
        cin >> id;
        cin.ignore();
        oppSnakeIds.insert(id);
    }

    unordered_map<int, Dir> lastDir;

    while (true) {
        int power_source_count;
        if (!(cin >> power_source_count)) return 0;
        cin.ignore();

        vector<unsigned char> energyGrid(width * height, 0);
        for (int i = 0; i < power_source_count; i++) {
            int x, y;
            cin >> x >> y;
            cin.ignore();
            if (inside(width, height, {x, y})) {
                energyGrid[cellId(width, x, y)] = 1;
            }
        }

        int snakebot_count;
        cin >> snakebot_count;
        cin.ignore();

        vector<Snake> snakes;
        snakes.reserve(snakebot_count);
        vector<int> occ(width * height, 0);

        for (int i = 0; i < snakebot_count; i++) {
            int snakebot_id;
            string body;
            cin >> snakebot_id >> body;
            cin.ignore();

            Snake s;
            s.id = snakebot_id;
            s.mine = mySnakeIds.count(snakebot_id) > 0;
            s.body = parseBody(body);
            s.dir = lastDir.count(s.id) ? lastDir[s.id] : UP;
            s.dir = inferDirFromBody(s.body, s.dir);

            for (const Pos& p : s.body) {
                if (inside(width, height, p)) occ[cellId(width, p)]++;
            }

            snakes.push_back(s);
        }

        auto chosen = chooseActions(width, height, grid, energyGrid, occ, snakes);

        vector<string> actions;
        for (const Snake& s : snakes) {
            if (!s.mine || s.body.empty()) continue;

            Dir d = chosen.count(s.id) ? chosen[s.id] : s.dir;
            if (d == opposite(s.dir)) d = s.dir;

            lastDir[s.id] = d;
            actions.push_back(to_string(s.id) + " " + dirToString(d));
        }

        if (actions.empty()) {
            cout << "WAIT" << endl;
        } else {
            for (int i = 0; i < (int)actions.size(); i++) {
                if (i) cout << ";";
                cout << actions[i];
            }
            cout << endl;
        }
    }
}