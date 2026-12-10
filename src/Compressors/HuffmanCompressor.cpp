#include "basecompressors/Compressors/HuffmanCompressor.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace basecompressors {

namespace {

constexpr std::size_t kSymbolCount = 256;

// Compressed layout (all multi-byte values are little-endian):
//   [0 .. 7]      original payload size, uint64
//   [8 .. 263]    code length of each of the 256 symbols (0 = symbol unused)
//   [264 .. ]     the encoded message, packed MSB-first into bytes
//
// Storing the code lengths is enough to rebuild the code: both sides derive the
// same canonical codes from them, so the tree itself does not have to be sent.
constexpr std::size_t kSizeFieldBytes = 8;
constexpr std::size_t kHeaderSize = kSizeFieldBytes + kSymbolCount;

using Frequencies = std::array<std::uint64_t, kSymbolCount>;
using Lengths = std::array<unsigned char, kSymbolCount>;
using Code = std::vector<unsigned char>;  // MSB-first bits
using Codes = std::array<Code, kSymbolCount>;

// Packs bits MSB-first into bytes.
class BitWriter {
public:
    void PutBit(unsigned bit) {
        current_ = static_cast<unsigned char>((current_ << 1) | (bit & 1u));
        if (++filled_ == 8) {
            bytes_.push_back(static_cast<char>(current_));
            current_ = 0;
            filled_ = 0;
        }
    }

    void PutCode(const Code& code) {
        for (const unsigned char bit : code) {
            PutBit(bit);
        }
    }

    // Pads the final partial byte with zero bits.
    void Flush() {
        if (filled_ != 0) {
            current_ = static_cast<unsigned char>(current_ << (8 - filled_));
            bytes_.push_back(static_cast<char>(current_));
            current_ = 0;
            filled_ = 0;
        }
    }

    [[nodiscard]] const std::string& data() const noexcept { return bytes_; }

private:
    std::string bytes_;
    unsigned char current_ = 0;
    int filled_ = 0;
};

// Reads an MSB-first bit stream produced by BitWriter.
class BitReader {
public:
    explicit BitReader(const std::string& bytes) : bytes_(bytes) {}

    // Returns the next bit through `bit`, or false once the stream is exhausted.
    bool GetBit(unsigned& bit) {
        if (bytePos_ >= bytes_.size()) {
            return false;
        }
        bit = (static_cast<unsigned char>(bytes_[bytePos_]) >> (7 - bitPos_)) & 1u;
        if (++bitPos_ == 8) {
            bitPos_ = 0;
            ++bytePos_;
        }
        return true;
    }

private:
    const std::string& bytes_;
    std::size_t bytePos_ = 0;
    int bitPos_ = 0;
};

// Builds the code lengths of an optimal prefix code for `frequencies`.
//
// The lengths are all the decoder needs: canonical codes are a deterministic
// function of them, so no tree has to be serialised.
Lengths BuildCodeLengths(const Frequencies& frequencies) {
    struct Node {
        std::uint64_t weight;
        int symbol;  // >= 0 for a leaf, -1 for an internal node.
        int left;
        int right;
    };

    std::vector<Node> nodes;

    // Min-heap over node indices; the index breaks weight ties so the result is
    // deterministic (a different-but-equally-optimal tree is also fine, since
    // the decoder derives the same codes from the lengths).
    const auto greater = [&nodes](int lhs, int rhs) {
        if (nodes[lhs].weight != nodes[rhs].weight) {
            return nodes[lhs].weight > nodes[rhs].weight;
        }
        return lhs > rhs;
    };
    std::priority_queue<int, std::vector<int>, decltype(greater)> heap(greater);

    for (int symbol = 0; symbol < static_cast<int>(kSymbolCount); ++symbol) {
        if (frequencies[symbol] != 0) {
            nodes.push_back(Node{frequencies[symbol], symbol, -1, -1});
            heap.push(static_cast<int>(nodes.size()) - 1);
        }
    }

    Lengths lengths{};

    // A lone symbol still gets a one-bit code, so the decoder can tell it apart
    // from an unused symbol (which has length 0).
    if (nodes.size() == 1) {
        lengths[nodes.front().symbol] = 1;
        return lengths;
    }

    while (heap.size() > 1) {
        const int first = heap.top();
        heap.pop();
        const int second = heap.top();
        heap.pop();

        nodes.push_back(Node{nodes[first].weight + nodes[second].weight, -1, first, second});
        heap.push(static_cast<int>(nodes.size()) - 1);
    }

    // Iterative post-order walk recording each leaf's depth, to avoid deep
    // recursion on pathological inputs.
    std::vector<std::pair<int, unsigned>> stack{{heap.top(), 0}};
    while (!stack.empty()) {
        const auto [node, depth] = stack.back();
        stack.pop_back();

        if (nodes[node].symbol >= 0) {
            lengths[nodes[node].symbol] = static_cast<unsigned char>(depth);
        } else {
            stack.emplace_back(nodes[node].left, depth + 1);
            stack.emplace_back(nodes[node].right, depth + 1);
        }
    }
    return lengths;
}

// Derives canonical codes from `lengths`: shorter codes come first, ties are
// broken by symbol order, and each code is the previous one incremented. Both
// the encoder and the decoder call this, which is what keeps them in sync.
Codes BuildCanonicalCodes(const Lengths& lengths) {
    std::vector<int> order;
    for (int symbol = 0; symbol < static_cast<int>(kSymbolCount); ++symbol) {
        if (lengths[symbol] != 0) {
            order.push_back(symbol);
        }
    }
    std::sort(order.begin(), order.end(), [&lengths](int lhs, int rhs) {
        if (lengths[lhs] != lengths[rhs]) {
            return lengths[lhs] < lengths[rhs];
        }
        return lhs < rhs;
    });

    Codes codes{};
    std::vector<unsigned char> nextCode;  // current code, MSB first
    int previousLength = 0;
    for (const int symbol : order) {
        const int length = lengths[symbol];
        if (length != previousLength) {
            nextCode.insert(nextCode.end(), static_cast<std::size_t>(length - previousLength), 0);
            previousLength = length;
        }
        codes[symbol] = nextCode;

        // Increment `nextCode` as a big-endian binary number.
        for (auto it = nextCode.rbegin(); it != nextCode.rend(); ++it) {
            if (*it == 0) {
                *it = 1;
                break;
            }
            *it = 0;
        }
    }
    return codes;
}

struct TrieNode {
    int child[2] = {-1, -1};
    int symbol = -1;
};

// Turns the canonical codes into a prefix tree used to decode bit by bit.
std::vector<TrieNode> BuildDecodeTrie(const Codes& codes) {
    std::vector<TrieNode> trie(1);
    for (int symbol = 0; symbol < static_cast<int>(kSymbolCount); ++symbol) {
        if (codes[symbol].empty()) {
            continue;
        }
        int node = 0;
        for (const unsigned char bit : codes[symbol]) {
            // Do not keep a reference into `trie` across push_back: growing the
            // vector may reallocate and invalidate it.
            int next = trie[node].child[bit & 1u];
            if (next == -1) {
                next = static_cast<int>(trie.size());
                trie.push_back(TrieNode{});
                trie[node].child[bit & 1u] = next;
            }
            node = next;
        }
        trie[node].symbol = symbol;
    }
    return trie;
}

// Reads the whole payload of `inputDescriptor` into a string.
std::string ReadAll(const IDataDescriptor& inputDescriptor, std::size_t size) {
    std::string buffer(size, '\0');
    if (size != 0) {
        inputDescriptor.readAll(buffer.data());
    }
    return buffer;
}

void AppendUint64(std::string& out, std::uint64_t value) {
    for (std::size_t i = 0; i < kSizeFieldBytes; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFFu));
    }
}

std::uint64_t ReadUint64(const std::string& in) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < kSizeFieldBytes; ++i) {
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(in[i])) << (8 * i);
    }
    return value;
}

}  // namespace

void HuffmanCompressor::Compress(const IDataDescriptor& inputDescriptor, IDataDescriptor& outputDescriptor,
                                 ILogger& logger) const {
    if (!inputDescriptor.isOpen()) {
        return;
    }

    const std::size_t inputSize = inputDescriptor.size();
    logger.StartCompress(inputSize);

    const std::string input = ReadAll(inputDescriptor, inputSize);

    if (!input.empty()) {
        Frequencies frequencies{};
        for (const unsigned char symbol : input) {
            ++frequencies[symbol];
        }

        const Lengths lengths = BuildCodeLengths(frequencies);
        const Codes codes = BuildCanonicalCodes(lengths);

        BitWriter writer;
        for (const unsigned char symbol : input) {
            writer.PutCode(codes[symbol]);
        }
        writer.Flush();

        std::string header;
        header.reserve(kHeaderSize);
        AppendUint64(header, static_cast<std::uint64_t>(input.size()));
        for (const unsigned char length : lengths) {
            header.push_back(static_cast<char>(length));
        }

        outputDescriptor.append(header.data(), header.size());
        if (!writer.data().empty()) {
            outputDescriptor.append(writer.data().data(), writer.data().size());
        }
    }

    logger.EndCompress(outputDescriptor.size());
}

void HuffmanCompressor::Decompress(const IDataDescriptor& inputDescriptor, IDataDescriptor& outputDescriptor,
                                   ILogger& logger) const {
    if (!inputDescriptor.isOpen()) {
        return;
    }

    const std::size_t inputSize = inputDescriptor.size();
    logger.StartDecompress(inputSize);

    const std::string input = ReadAll(inputDescriptor, inputSize);

    if (!input.empty()) {
        if (input.size() < kHeaderSize) {
            throw std::runtime_error("HuffmanCompressor: truncated header");
        }

        const std::uint64_t outputSize = ReadUint64(input);

        Lengths lengths{};
        for (std::size_t symbol = 0; symbol < kSymbolCount; ++symbol) {
            lengths[symbol] = static_cast<unsigned char>(input[kSizeFieldBytes + symbol]);
        }

        if (outputSize != 0) {
            const Codes codes = BuildCanonicalCodes(lengths);
            const std::vector<TrieNode> trie = BuildDecodeTrie(codes);

            const std::string body = input.substr(kHeaderSize);
            BitReader reader(body);

            std::string output;
            output.reserve(static_cast<std::size_t>(outputSize));
            for (std::uint64_t i = 0; i < outputSize; ++i) {
                int node = 0;
                while (trie[node].symbol < 0) {
                    unsigned bit = 0;
                    if (!reader.GetBit(bit)) {
                        throw std::runtime_error("HuffmanCompressor: unexpected end of bit stream");
                    }
                    node = trie[node].child[bit & 1u];
                    if (node == -1) {
                        throw std::runtime_error("HuffmanCompressor: invalid code");
                    }
                }
                output.push_back(static_cast<char>(trie[node].symbol));
            }
            outputDescriptor.append(output.data(), output.size());
        }
    }

    logger.EndDecompress(outputDescriptor.size());
}

}  // namespace basecompressors
