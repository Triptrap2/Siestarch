#include "archiver/huffman.hpp"
#include <algorithm>
#include <queue>
#include <memory>
#include <stdexcept>

namespace siesta
{
    namespace
    {
        struct Node
        {
            std::uint64_t count;
            int symbol;
            Node *left{};
            Node *right{};
        };
        struct NodeOrder
        {
            bool operator()(const Node *a, const Node *b) const { return a->count != b->count ? a->count > b->count : a->symbol > b->symbol; }
        };
        std::array<std::uint8_t, 256> lengths_for(const Frequencies &f)
        {
            std::vector<std::unique_ptr<Node>> nodes;
            std::priority_queue<Node *, std::vector<Node *>, NodeOrder> q;
            for (int i = 0; i < 256; ++i)
                if (f[i])
                {
                    nodes.push_back(std::make_unique<Node>(Node{f[i], i}));
                    q.push(nodes.back().get());
                }
            std::array<std::uint8_t, 256> lens{};
            if (q.empty())
                return lens;
            if (q.size() == 1)
            {
                lens[q.top()->symbol] = 1;
                return lens;
            }
            while (q.size() > 1)
            {
                auto a = q.top();
                q.pop();
                auto b = q.top();
                q.pop();
                nodes.push_back(std::make_unique<Node>(Node{a->count + b->count, std::min(a->symbol, b->symbol), a, b}));
                q.push(nodes.back().get());
            }
            auto walk = [&](auto &&self, const Node *n, std::uint8_t depth) -> void
            { if(!n->left) { lens[n->symbol]=depth; return; } self(self,n->left,static_cast<std::uint8_t>(depth+1)); self(self,n->right,static_cast<std::uint8_t>(depth+1)); };
            walk(walk, q.top(), 0);
            return lens;
        }
    }

    std::array<Code, 256> make_codes(const Frequencies &f)
    {
        auto lens = lengths_for(f);
        std::vector<std::pair<int, int>> order;
        for (int s = 0; s < 256; ++s)
            if (lens[s])
            {
                if (lens[s] > 63)
                    throw std::runtime_error("Huffman code exceeds supported width");
                order.emplace_back(lens[s], s);
            }
        std::sort(order.begin(), order.end());
        std::array<Code, 256> result{};
        std::uint64_t code = 0;
        int previous = 0;
        for (auto [len, s] : order)
        {
            code <<= (len - previous);
            result[s] = {code, static_cast<std::uint8_t>(len)};
            ++code;
            previous = len;
        }
        return result;
    }

    std::vector<std::uint8_t> encode(const std::vector<std::uint8_t> &input, const std::array<Code, 256> &codes, std::uint64_t &bit_count)
    {
        bit_count = 0;
        for (auto b : input)
            bit_count += codes[b].length;
        std::vector<std::uint8_t> out((bit_count + 7) / 8, 0);
        std::uint64_t pos = 0;
        for (auto b : input)
        {
            const auto c = codes[b];
            for (int i = c.length - 1; i >= 0; --i)
            {
                if ((c.bits >> i) & 1u)
                    out[pos / 8] |= static_cast<std::uint8_t>(1u << (7 - (pos % 8)));
                ++pos;
            }
        }
        return out;
    }

    std::vector<std::uint8_t> decode(const std::vector<std::uint8_t> &packed, std::uint64_t bit_count, const Frequencies &f, std::uint64_t expected_size)
    {
        if (bit_count > packed.size() * 8ull)
            throw std::runtime_error("Archive payload bit count is invalid");
        auto codes = make_codes(f);
        struct DNode
        {
            int symbol{-1};
            int child[2]{-1, -1};
        };
        std::vector<DNode> tree(1);
        for (int s = 0; s < 256; ++s)
            if (codes[s].length)
            {
                int at = 0;
                for (int i = codes[s].length - 1; i >= 0; --i)
                {
                    int bit = (codes[s].bits >> i) & 1u;
                    if (tree[at].child[bit] < 0)
                    {
                        tree[at].child[bit] = static_cast<int>(tree.size());
                        tree.push_back({});
                    }
                    at = tree[at].child[bit];
                }
                if (tree[at].symbol >= 0)
                    throw std::runtime_error("Invalid Huffman table");
                tree[at].symbol = s;
            }
        std::vector<std::uint8_t> out;
        out.reserve(static_cast<std::size_t>(expected_size));
        int at = 0;
        for (std::uint64_t p = 0; p < bit_count; ++p)
        {
            int bit = (packed[p / 8] >> (7 - (p % 8))) & 1u;
            at = tree[at].child[bit];
            if (at < 0)
                throw std::runtime_error("Payload does not match Huffman table");
            if (tree[at].symbol >= 0)
            {
                out.push_back(static_cast<std::uint8_t>(tree[at].symbol));
                if (out.size() > expected_size)
                    throw std::runtime_error("Payload expands beyond declared size");
                at = 0;
            }
        }
        if (at != 0 || out.size() != expected_size)
        {
            throw std::runtime_error("Archive ended before expected output was decoded");
        }
        return out;
    }
}
