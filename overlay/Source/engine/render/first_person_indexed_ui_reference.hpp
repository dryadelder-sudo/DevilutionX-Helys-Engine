#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "engine/render/first_person_native_ui.hpp"

namespace devilution::first_person {

// CPU reference for the same ordered indexed commands used by fp_ui.frag.
// The caller supplies the indexed world target. Depth labels and RGBA
// composition use separate passes and are outside this command consumer.
inline void ReplayIndexedUi(const NativeUiFrame &frame, std::vector<uint8_t> &target,
    const uint8_t *blend, const std::vector<uint32_t> &resident = {}, uint32_t residentBase = 0)
{
    if (frame.failed || !frame.labels.empty() || !blend || frame.width == 0 || frame.height == 0
        || frame.width > 4096 || frame.height > 4096 || target.size() != size_t(frame.width) * frame.height
        || frame.commands.size() > NativeUiFrame::MaxCommands || frame.payload.size() > NativeUiFrame::MaxPayload)
        throw std::invalid_argument("Invalid indexed UI target or command frame");

    const auto assets = [&](const NativeUiCommand &command) -> const std::vector<uint32_t> & {
        return command.residentAsset ? resident : frame.payload;
    };
    const auto offset = [&](const NativeUiCommand &command) -> size_t {
        return command.residentAsset ? command.arg - residentBase : command.arg;
    };

    size_t maxCopy = 0;
    for (const auto &command : frame.commands) {
        const auto &rect = command.rect;
        if (rect.Empty() || rect.x < 0 || rect.y < 0 || unsigned(rect.x) >= frame.width
            || unsigned(rect.y) >= frame.height || unsigned(rect.w) > frame.width - unsigned(rect.x)
            || unsigned(rect.h) > frame.height - unsigned(rect.y))
            throw std::invalid_argument("Indexed UI command outside target");
        if (NativeUiReadsTarget(command.op)) {
            const auto source = NativeUiSourceRect(command);
            if (command.arg >= frame.width || command.sourceY >= frame.height
                || unsigned(source.w) > frame.width - command.arg || unsigned(source.h) > frame.height - command.sourceY
                || (command.op == NativeUiOp::Zoom2x && command.flags > 3))
                throw std::invalid_argument("Indexed UI copy source outside target");
            maxCopy = std::max(maxCopy, size_t(source.w) * source.h);
        } else if (NativeUiUsesAsset(command.op)) {
            const size_t count = command.op == NativeUiOp::Map ? 64 : (size_t(rect.w) * rect.h + 1) / 2;
            const auto &source = assets(command);
            if ((command.residentAsset && command.arg < residentBase) || offset(command) > source.size()
                || count > source.size() - offset(command))
                throw std::invalid_argument("Indexed UI asset outside source bounds");
        } else if ((command.op != NativeUiOp::Solid && command.op != NativeUiOp::BlendSolid) || command.arg > 255) {
            throw std::invalid_argument("Invalid indexed UI operation or color");
        }
    }

    // Snapshot the preceding target for overlapping copies, so one command's
    // writes cannot feed back into its own source. Allocate before mutating.
    std::vector<uint8_t> copy(maxCopy);
    for (const auto &command : frame.commands) {
        const auto &rect = command.rect;
        const bool readsTarget = NativeUiReadsTarget(command.op);
        const auto sourceRect = readsTarget ? NativeUiSourceRect(command) : NativeUiRect {};
        if (readsTarget) {
            for (int y = 0; y < sourceRect.h; ++y) {
                const auto row = target.begin() + size_t(sourceRect.y + y) * frame.width + sourceRect.x;
                std::copy_n(row, sourceRect.w, copy.begin() + size_t(y) * sourceRect.w);
            }
        }
        const auto &source = assets(command);
        for (int y = 0; y < rect.h; ++y) {
            for (int x = 0; x < rect.w; ++x) {
                const size_t pixel = size_t(y) * rect.w + x;
                auto &destination = target[size_t(rect.y + y) * frame.width + rect.x + x];
                switch (command.op) {
                case NativeUiOp::Solid:
                    destination = uint8_t(command.arg);
                    break;
                case NativeUiOp::BlendSolid:
                    destination = blend[command.arg * 256 + destination];
                    break;
                case NativeUiOp::Pixels:
                case NativeUiOp::BlendPixels: {
                    const uint16_t covered = uint16_t(source[offset(command) + pixel / 2] >> ((pixel % 2) * 16));
                    if (covered != 0) {
                        const auto index = uint8_t(covered);
                        destination = command.op == NativeUiOp::Pixels ? index : blend[unsigned(index) * 256 + destination];
                    }
                    break;
                }
                case NativeUiOp::Map: {
                    const auto word = source[offset(command) + destination / 4];
                    destination = uint8_t(word >> ((destination % 4) * 8));
                    break;
                }
                case NativeUiOp::Copy:
                    if (!command.flags || copy[pixel] != 0) destination = copy[pixel];
                    break;
                case NativeUiOp::Zoom2x: {
                    const int sx = NativeUiZoomSample(x, command.flags & 1);
                    const int sy = NativeUiZoomSample(y, (command.flags >> 1) & 1);
                    destination = copy[size_t(sy) * sourceRect.w + sx];
                    break;
                }
                }
            }
        }
    }
}

} // namespace devilution::first_person
