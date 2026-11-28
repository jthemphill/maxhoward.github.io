#pragma once
#include "model.hpp"

struct Edge {
    Child child;
    float prior{}, sum{};
    int visits{}, node{-1};
};
struct Node {
    std::vector<Edge> edges;
    int visits{};
    bool forced{};
};
struct Puct {
    const Net &net;
    std::vector<Node> nodes;
    explicit Puct(const Net &model) : net(model) {}
    float expand(int idx, const Board &board) {
        Node &n = nodes[idx];
        float maximum = -1e9f;
        children(board, [&](Child c) {
            if (c.move.win) {
                n.edges = {{c, 1}};
                n.forced = true;
                return false;
            }
            float logit = net.predict(features(c.next)).policy;
            n.edges.push_back({c, logit});
            maximum = std::max(maximum, logit);
            return true;
        });
        if (n.forced)
            return 1;
        float total = 0;
        for (auto &e : n.edges)
            total += (e.prior = std::exp(e.prior - maximum));
        for (auto &e : n.edges)
            e.prior /= total;
        return std::tanh(net.predict(features(board)).value);
    }
    float visit(int idx, int depth) {
        if (nodes[idx].forced)
            return 1;
        auto &edges = nodes[idx].edges;
        int best = 0;
        float high = -1e9f, c = 1.75f * std::sqrt(float(1 + nodes[idx].visits));
        for (int i = 0; i < int(edges.size()); ++i) {
            auto &e = edges[i];
            float q = e.visits ? e.sum / e.visits : 0.f;
            float rank = q + c * e.prior / (1 + e.visits);
            if (rank > high) {
                high = rank;
                best = i;
            }
        }
        int next = edges[best].node;
        float value = 0;
        if (next < 0) {
            Board after = edges[best].child.next;
            next = int(nodes.size());
            edges[best].node = next;
            nodes.emplace_back();
            value = -expand(next, after);
        } else if (depth < 128)
            value = -visit(next, depth + 1);
        auto &e = nodes[idx].edges[best];
        ++nodes[idx].visits;
        ++e.visits;
        e.sum += value;
        return value;
    }
    std::vector<Edge> run(const Board &b, int simulations, std::mt19937 *rng = nullptr) {
        nodes.clear();
        nodes.reserve(simulations + 1);
        nodes.emplace_back();
        expand(0, b);
        if (nodes[0].forced) {
            nodes[0].edges.front().visits = simulations;
            return std::move(nodes[0].edges);
        }
        if (rng) {
            auto &edges = nodes[0].edges;
            std::gamma_distribution<float> gamma(10.f / edges.size(), 1.f);
            std::vector<float> noise;
            float total = 0;
            for (std::size_t i = 0; i < edges.size(); ++i) {
                noise.push_back(gamma(*rng));
                total += noise.back();
            }
            for (std::size_t i = 0; i < edges.size(); ++i)
                edges[i].prior = .75f * edges[i].prior + .25f * noise[i] / total;
        }
        for (int i = 0; i < simulations; ++i)
            visit(0, 0);
        return std::move(nodes[0].edges);
    }
};
