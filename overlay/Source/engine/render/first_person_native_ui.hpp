#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace devilution::first_person {

// Ordered native indexed UI commands. No destination pixels are written on
// the CPU. Source texels carry explicit coverage: index 0 and 254 are valid.
struct NativeUiRect {
    int x=0,y=0,w=0,h=0;
    bool Empty()const{return w<=0||h<=0;}
};
inline NativeUiRect UiIntersect(NativeUiRect a,NativeUiRect b)
{
    const int x=std::max(a.x,b.x),y=std::max(a.y,b.y);
    return {x,y,std::max(0,std::min(a.x+a.w,b.x+b.w)-x),
        std::max(0,std::min(a.y+a.h,b.y+b.h)-y)};
}
enum class NativeUiOp:uint32_t { Solid, Pixels, BlendSolid, BlendPixels, Map, Copy, Zoom2x };
struct NativeUiCommand {
    NativeUiRect rect;
    NativeUiOp op=NativeUiOp::Solid;
    uint32_t arg=0,sourceY=0,flags=0;
    float depth=-1;
    bool residentAsset=false;
    unsigned targetReadDepth=0;
};
// Keep in sync with TargetReadLimit in fp_ui.frag.
inline constexpr unsigned NativeUiTargetReadLimit=8;

inline bool NativeUiReadsTarget(NativeUiOp op)
{
    return op == NativeUiOp::Copy || op == NativeUiOp::Zoom2x;
}
inline int NativeUiZoomSample(int coordinate, unsigned phase)
{
    return (coordinate + static_cast<int>(phase)) / 2;
}
inline NativeUiRect NativeUiSourceRect(const NativeUiCommand &command)
{
    int width = command.rect.w;
    int height = command.rect.h;
    if (command.op == NativeUiOp::Zoom2x) {
        width = 1 + NativeUiZoomSample(width - 1, command.flags & 1);
        height = 1 + NativeUiZoomSample(height - 1, (command.flags >> 1) & 1);
    }
    return {static_cast<int>(command.arg), static_cast<int>(command.sourceY), width, height};
}
inline bool NativeUiUsesAsset(NativeUiOp op)
{
    return op == NativeUiOp::Pixels || op == NativeUiOp::BlendPixels || op == NativeUiOp::Map;
}
inline uint32_t NativeUiArgument(const NativeUiCommand &command, uint32_t pixels)
{
    return NativeUiUsesAsset(command.op) && !command.residentAsset ? pixels + command.arg : command.arg;
}

struct NativeUiPacket {
    uint32_t header=0,payload=0;
    size_t words=0;
};
inline constexpr unsigned NativeUiTile = 32;
struct NativeUiTileBounds {
    unsigned left, top, right, bottom;
    bool operator==(const NativeUiTileBounds &other) const
    {
        return left == other.left && top == other.top && right == other.right && bottom == other.bottom;
    }
    template<class Visit> void VisitTiles(unsigned stride, Visit visit) const
    {
        for (unsigned y = top; y <= bottom; ++y)
            for (unsigned x = left; x <= right; ++x)
                visit(size_t(y) * stride + x);
    }
};
class NativeUiTileLists {
public:
    std::vector<std::vector<uint32_t>> bins;
    size_t dirtyTiles = 0, references = 0, peakOccupancy = 0;

    void Update(unsigned width, unsigned height, const std::vector<NativeUiCommand> &commands, size_t maxRefs)
    {
        const unsigned tx = (width + NativeUiTile - 1) / NativeUiTile;
        const unsigned ty = (height + NativeUiTile - 1) / NativeUiTile;
        next_.clear();
        references = 0;
        for (const auto &command : commands) {
            const auto &r = command.rect;
            if (r.Empty() || r.x < 0 || r.y < 0 || r.x >= int(width) || r.y >= int(height)
                || r.w > int(width) - r.x || r.h > int(height) - r.y)
                throw std::runtime_error("Native UI command bounds");
            const NativeUiTileBounds tile { unsigned(r.x) / NativeUiTile, unsigned(r.y) / NativeUiTile,
                unsigned(r.x + r.w - 1) / NativeUiTile, unsigned(r.y + r.h - 1) / NativeUiTile };
            references += size_t(tile.right - tile.left + 1) * (tile.bottom - tile.top + 1);
            if (references > maxRefs)
                throw std::runtime_error("Native UI tile budget");
            next_.push_back(tile);
        }

        const bool resized = tx != columns_ || ty != rows_;
        dirty_.assign(size_t(tx) * ty, resized);
        if (resized) {
            bins.clear();
            bins.resize(dirty_.size());
        } else {
            const auto mark = [&](const NativeUiTileBounds &bounds) {
                bounds.VisitTiles(tx, [&](size_t tile) { dirty_[tile] = true; });
            };
            for (size_t i = 0; i < std::max(previous_.size(), next_.size()); ++i) {
                if (i < previous_.size() && i < next_.size() && previous_[i] == next_[i])
                    continue;
                if (i < previous_.size()) mark(previous_[i]);
                if (i < next_.size()) mark(next_[i]);
            }
        }
        dirtyTiles = std::count(dirty_.begin(), dirty_.end(), true);
        if (dirtyTiles != 0) {
            // Invalidate before changing lists so an allocation failure cannot leave a
            // partially updated list eligible for reuse.
            columns_ = 0;
            for (size_t tile = 0; tile < bins.size(); ++tile)
                if (dirty_[tile]) bins[tile].clear();
            for (size_t i = 0; i < next_.size(); ++i)
                next_[i].VisitTiles(tx, [&](size_t tile) {
                    if (dirty_[tile]) bins[tile].push_back(uint32_t(i));
                });
            peakOccupancy = 0;
            for (const auto &bin : bins)
                peakOccupancy = std::max(peakOccupancy, bin.size());
        }
        columns_ = tx;
        rows_ = ty;
        previous_.swap(next_);
    }

private:
    unsigned columns_ = 0, rows_ = 0;
    std::vector<NativeUiTileBounds> previous_, next_;
    std::vector<uint8_t> dirty_;
};

struct NativeUiFrame {
    static constexpr unsigned Tile=NativeUiTile;
    static constexpr size_t MaxCommands=65536,MaxPayload=4U*1024U*1024U,MaxRefs=2U*1024U*1024U;
    unsigned width=0,height=0;
    bool failed=false;
    uint64_t clxHits=0,clxDecodes=0;
    double clxMs=0;
    std::vector<NativeUiCommand> commands,labels;
    std::vector<uint32_t> payload;

    void Reset(unsigned w=0,unsigned h=0)
    {
        clxHits=clxDecodes=0;clxMs=0;
        width=w;height=h;failed=false;commands.clear();labels.clear();payload.clear();
    }
    void Add(NativeUiCommand cmd)
    {
        if(failed)return;
        if(commands.size()+labels.size()>=MaxCommands){failed=true;return;}
        if(cmd.depth>=0) {
            if(cmd.op!=NativeUiOp::Solid&&cmd.op!=NativeUiOp::Pixels){failed=true;return;}
            labels.push_back(cmd);
        } else commands.push_back(cmd);
    }
    // A read samples the target strictly before its own command. Bound the
    // longest possible dependency chain using conservative rectangle overlap.
    void AddCopy(NativeUiCommand cmd)
    {
        if (!NativeUiReadsTarget(cmd.op) || cmd.rect.Empty()
            || cmd.arg >= width || cmd.sourceY >= height
            || (cmd.op == NativeUiOp::Zoom2x && cmd.flags > 3)) {
            failed = true;
            return;
        }
        const auto source = NativeUiSourceRect(cmd);
        if (unsigned(source.w) > width - cmd.arg || unsigned(source.h) > height - cmd.sourceY) {
            failed = true;
            return;
        }
        cmd.targetReadDepth = 1;
        for (const auto &prior : commands) {
            if (NativeUiReadsTarget(prior.op) && !UiIntersect(source, prior.rect).Empty())
                cmd.targetReadDepth = std::max(cmd.targetReadDepth, std::max(1U, prior.targetReadDepth) + 1U);
        }
        if (cmd.targetReadDepth > NativeUiTargetReadLimit) {
            failed = true;
            return;
        }
        Add(cmd);
    }
    template<class Pixel> void Pixels(NativeUiRect rect,NativeUiOp op,float depth,Pixel pixel)
    {
        if(failed||rect.Empty())return;
        const size_t count=size_t(rect.w)*rect.h,words=(count+1)/2;
        if(words>MaxPayload||payload.size()>MaxPayload-words){failed=true;return;}
        const uint32_t start=uint32_t(payload.size());
        payload.resize(payload.size()+words,0);
        size_t i=0;
        for(int y=0;y<rect.h;++y)for(int x=0;x<rect.w;++x,++i)
            payload[start+i/2]|=uint32_t(pixel(x,y))<<((i%2)*16);
        Add({rect,op,start,0,0,depth});
    }
    void Map(NativeUiRect rect,const uint8_t *table,float depth)
    {
        if(failed||rect.Empty())return;
        if(!table||payload.size()>MaxPayload-64){failed=true;return;}
        const uint32_t start=uint32_t(payload.size());
        payload.resize(payload.size()+64,0);
        for(unsigned i=0;i<256;++i)payload[start+i/4]|=uint32_t(table[i])<<((i%4)*8);
        Add({rect,NativeUiOp::Map,start,0,0,depth});
    }
    NativeUiPacket Append(std::vector<uint32_t> &words,const uint8_t *blend,size_t maxWords,uint32_t base=0, NativeUiTileLists *retained=nullptr)const
    {
        if(failed||!blend||!width||!height||width>4096||height>4096)
            throw std::runtime_error("Invalid native UI command frame");
        const size_t begin=words.size();
        const auto room=[&](size_t n){
            if(n>maxWords||words.size()>maxWords-n)throw std::runtime_error("Native UI storage budget");
        };
        const auto reserve=[&](size_t n){
            room(n);const uint32_t offset=uint32_t(words.size());words.resize(words.size()+n,0);return offset;
        };
        const uint32_t header=reserve(8);
        // Keep the 64 KiB table at a stable address when the transient
        // asset count or size changes. The shader follows header offsets.
        const uint32_t lookup=reserve(65536/4);
        for(unsigned i=0;i<65536;++i)words[lookup+i/4]|=uint32_t(blend[i])<<((i%4)*8);
        const unsigned tx=(width+Tile-1)/Tile;
        NativeUiTileLists fresh;
        auto &lists = retained != nullptr ? *retained : fresh;
        lists.Update(width, height, commands, MaxRefs);
        const auto &bins = lists.bins;
        const uint32_t tiles=reserve(bins.size()*2);
        const uint32_t records=reserve(commands.size()*8);
        for(size_t i=0;i<bins.size();++i){
            const auto &bin=bins[i];const uint32_t off=reserve(bin.size());
            std::copy(bin.begin(),bin.end(),words.begin()+off);
            words[tiles+i*2]=base+off;words[tiles+i*2+1]=uint32_t(bin.size());
        }
        // Keep ordered command slots and the tile directory independent of
        // variable-length transient texels. Offsets in the header remain absolute.
        const uint32_t pixels=reserve(payload.size());
        std::copy(payload.begin(),payload.end(),words.begin()+pixels);
        for (size_t i = 0; i < commands.size(); ++i) {
            const auto &c=commands[i];const auto &r=c.rect;
            const size_t off=records+i*8;
            words[off]=uint32_t(c.op);words[off+1]=uint32_t(r.x);words[off+2]=uint32_t(r.y);
            words[off+3]=uint32_t(r.w);words[off+4]=uint32_t(r.h);
            words[off+5] = NativeUiArgument(c, base + pixels);
            words[off+6]=c.sourceY;
            words[off+7]=c.flags|(c.targetReadDepth<<8);
        }
        words[header]=width;words[header+1]=height;words[header+2]=tx;
        words[header+3]=base+tiles;words[header+4]=base+records;words[header+5]=base+lookup;
        words[header+6]=uint32_t(commands.size());words[header+7]=Tile;
        return {base+header,base+pixels,words.size()-begin};
    }
};

// Relocate larger exact assets into the append-only renderer atlas. Keep
// small and uncached assets in the ordered packet, including label pixels.
template<class Intern>
size_t PackResidentUi(const NativeUiFrame &source, NativeUiFrame &frame, Intern &&intern)
{
    frame.Reset(source.width, source.height);
    frame.failed = source.failed;
    frame.commands = source.commands;
    frame.labels = source.labels;
    size_t residentWords = 0;
    const auto relocate = [&](NativeUiCommand &cmd) {
        if (!NativeUiUsesAsset(cmd.op) || cmd.residentAsset) return;
        if (cmd.rect.Empty()) throw std::runtime_error("Invalid UI asset rectangle");
        const auto count = cmd.op == NativeUiOp::Map ? 64 : (size_t(cmd.rect.w) * cmd.rect.h + 1) / 2;
        if (cmd.arg > source.payload.size() || count > source.payload.size() - cmd.arg)
            throw std::runtime_error("Invalid UI asset offset");
        const auto *pixels = source.payload.data() + cmd.arg;
        constexpr uint32_t Missing = UINT32_MAX;
        const auto resident = count >= 128 ? intern(pixels, count) : Missing;
        if (resident != Missing) {
            cmd.arg = resident;
            cmd.residentAsset = true;
            residentWords += count;
        } else {
            cmd.arg = uint32_t(frame.payload.size());
            frame.payload.insert(frame.payload.end(), pixels, pixels + count);
        }
    };
    for (auto &cmd : frame.commands) relocate(cmd);
    for (auto &label : frame.labels) relocate(label);
    return residentWords;
}

// Absolute offsets depend on the caller's sparse or contiguous packet base.
class NativeUiPacketCache {
public:
    uint64_t exactHits = 0, layoutHits = 0, layoutMisses = 0;
    enum Miss : uint32_t { Cold=1, Viewport=2, Base=4, PayloadSize=8, Count=16, Rect=32, Residency=64, Budget=128 };
    uint32_t miss = 0;
    size_t dirtyTiles = 0;
    size_t TileReferences() const { return tiles_.references; }
    size_t PeakTileOccupancy() const { return tiles_.peakOccupancy; }
    NativeUiPacket Append(const NativeUiFrame &frame, std::vector<uint32_t> &words,
        const uint8_t *blend, size_t maxWords, uint32_t base=0)
    {
        const auto sameRect = [](const NativeUiCommand &a, const NativeUiCommand &b) {
            return a.rect.x == b.rect.x && a.rect.y == b.rect.y && a.rect.w == b.rect.w && a.rect.h == b.rect.h;
        };
        const auto sameFields = [](const NativeUiCommand &a, const NativeUiCommand &b) {
            return a.op == b.op && a.arg == b.arg && a.sourceY == b.sourceY
                && a.flags == b.flags && a.residentAsset == b.residentAsset
                && a.targetReadDepth == b.targetReadDepth;
        };
        miss = 0;
        dirtyTiles = 0;
        if (!valid_) {
            miss |= Cold;
        } else {
            if (frame.width != width_ || frame.height != height_) miss |= Viewport;
            if (base + words.size() != packet_.header) miss |= Base;
            if (frame.payload.size() != payload_.size()) miss |= PayloadSize;
            if (frame.commands.size() != commands_.size()) miss |= Count;
            const auto nextWords = packet_.words - payload_.size() + frame.payload.size();
            if (words.size() > maxWords || nextWords > maxWords - words.size() || nextWords > MaxCachedWords)
                miss |= Budget;
            for (size_t i = 0; i < std::min(frame.commands.size(), commands_.size()); ++i) {
                if (!sameRect(frame.commands[i], commands_[i])) miss |= Rect;
                if (frame.commands[i].residentAsset != commands_[i].residentAsset) miss |= Residency;
            }
        }
        if ((miss & ~(Residency | PayloadSize)) == 0 && !frame.failed && blend != nullptr) {
            const bool sameBlend = std::equal(blend_.begin(), blend_.end(), blend);
            const bool samePayload = frame.payload == payload_;
            const bool sameCommands = std::equal(commands_.begin(), commands_.end(), frame.commands.begin(), sameFields);
            if (sameBlend && samePayload && sameCommands) {
                ++exactHits;
            } else {
                ++layoutHits;
                if (!samePayload) {
                    payload_ = frame.payload;
                    const size_t start = packet_.payload - packet_.header;
                    packed_.resize(start + payload_.size());
                    std::copy(payload_.begin(), payload_.end(), packed_.begin() + start);
                    packet_.words = packed_.size();
                }
                if (!sameBlend) {
                    std::copy_n(blend, blend_.size(), blend_.begin());
                    const size_t lookup = packed_[5] - packet_.header;
                    for (size_t i = 0; i < blend_.size(); i += 4)
                        packed_[lookup + i / 4] = uint32_t(blend[i]) | (uint32_t(blend[i+1]) << 8)
                            | (uint32_t(blend[i+2]) << 16) | (uint32_t(blend[i+3]) << 24);
                }
                if (!sameCommands) {
                    const size_t records = packed_[4] - packet_.header;
                    for (size_t i = 0; i < frame.commands.size(); ++i) {
                        const auto &cmd = frame.commands[i];
                        const size_t off = records + i * 8;
                        packed_[off] = uint32_t(cmd.op);
                        packed_[off + 5] = NativeUiArgument(cmd, packet_.payload);
                        packed_[off + 6] = cmd.sourceY;
                        packed_[off + 7] = cmd.flags | (cmd.targetReadDepth << 8);
                    }
                    commands_ = frame.commands;
                }
            }
            words.insert(words.end(), packed_.begin(), packed_.end());
            return packet_;
        }

        ++layoutMisses;
        valid_ = false;
        const auto packet = frame.Append(words, blend, maxWords, base, &tiles_);
        dirtyTiles = tiles_.dirtyTiles;
        if (packet.words > MaxCachedWords) {
            valid_ = false;
            return packet;
        }
        valid_ = false;
        width_ = frame.width;
        height_ = frame.height;
        commands_ = frame.commands;
        payload_ = frame.payload;
        std::copy_n(blend, blend_.size(), blend_.begin());
        packed_.assign(words.begin() + (packet.header - base), words.end());
        packet_ = packet;
        valid_ = true;
        return packet;
    }

private:
    static constexpr size_t MaxCachedWords = 1024U * 1024U;
    NativeUiTileLists tiles_;
    bool valid_ = false;
    unsigned width_ = 0, height_ = 0;
    NativeUiPacket packet_;
    std::array<uint8_t, 65536> blend_ {};
    std::vector<NativeUiCommand> commands_;
    std::vector<uint32_t> payload_, packed_;
};

// CLX is source artwork, encoded bottom-up. Decode into an asset, not a
// screen-sized target. Transparent runs may cross row boundaries.
inline bool DecodeNativeUiClx(const uint8_t *src,size_t bytes,unsigned w,unsigned h,
    const uint8_t *trn,std::vector<uint16_t> &result)
{
    if(!src||!w||!h||size_t(w)*h>NativeUiFrame::MaxPayload*2)return false;
    const size_t total=size_t(w)*h;
    result.assign(total,0);
    size_t read=0,pos=0;
    while(read<bytes) {
        const unsigned code=src[read++];
        const bool transparent=code<128,fill=code>=128&&code<=190;
        const unsigned n=transparent?code:fill?191-code:256-code;
        if(!n||n>total-pos)return false;
        if(transparent){pos+=n;continue;}
        if((fill?1:n)>bytes-read)return false;
        for(unsigned i=0;i<n;++i,++pos) {
            const uint8_t index=src[read+(fill?0:i)];
            result[(h-1-pos/w)*w+pos%w]=uint16_t(256+(trn?trn[index]:index));
        }
        read+=fill?1:n;
    }
    return true;
}

// The pointer selects a slot only. Byte comparisons prove identity even
// when a sprite or translation table has been replaced at the same address.
class NativeUiClxCache {
public:
    const std::vector<uint16_t> *Decode(NativeUiFrame &frame, const uint8_t *src, size_t size,
        unsigned width, unsigned height, const uint8_t *translation, std::vector<uint16_t> &largeAsset)
    {
        const auto start = std::chrono::steady_clock::now();
        const auto finish = [&](const std::vector<uint16_t> *result) {
            frame.clxMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return result;
        };
        if (src == nullptr || !width || !height)
            return finish(nullptr);
        constexpr size_t MaxCachedPixels = 32768;
        constexpr size_t MaxEncodedBytes = 65536;
        if (width > MaxCachedPixels / height || size > MaxEncodedBytes) {
            ++frame.clxDecodes;
            return finish(DecodeNativeUiClx(src, size, width, height, translation, largeAsset) ? &largeAsset : nullptr);
        }
        const uintptr_t address = reinterpret_cast<uintptr_t>(src);
        auto &bucket = entries_[((address >> 3) ^ (address >> 11)) % entries_.size()];
        for (auto &candidate : bucket) {
            if (candidate.width == width && candidate.height == height && candidate.encoded.size() == size
                && candidate.translated == (translation != nullptr)
                && std::equal(candidate.encoded.begin(), candidate.encoded.end(), src)
                && (translation == nullptr || std::equal(candidate.translation.begin(), candidate.translation.end(), translation))) {
                candidate.lastUse = ++sequence_;
                ++frame.clxHits;
                return finish(&candidate.pixels);
            }
        }
        ++frame.clxDecodes;
        if (!DecodeNativeUiClx(src, size, width, height, translation, scratch_))
            return finish(nullptr);
        auto &entry = *std::min_element(bucket.begin(), bucket.end(),
            [](const Entry &a, const Entry &b) { return a.lastUse < b.lastUse; });
        entry.width = 0;
        entry.lastUse = ++sequence_;
        entry.encoded.assign(src, src + size);
        entry.pixels = scratch_;
        entry.translated = translation != nullptr;
        if (translation != nullptr)
            std::copy_n(translation, entry.translation.size(), entry.translation.begin());
        entry.width = width;
        entry.height = height;
        return finish(&entry.pixels);
    }

private:
    struct Entry {
        unsigned width=0,height=0;
        uint64_t lastUse=0;
        bool translated=false;
        std::array<uint8_t, 256> translation {};
        std::vector<uint8_t> encoded;
        std::vector<uint16_t> pixels;
    };
    uint64_t sequence_ = 0;
    std::array<std::array<Entry, 4>, 16> entries_;
    std::vector<uint16_t> scratch_;
};

struct NativeUiCaptureState {
    NativeUiClxCache clx;
    const void *target=nullptr;
    NativeUiFrame frame;
    float depth=-1;
    void Begin(const void *surface,unsigned w,unsigned h)
    {
        target=surface;frame.Reset(w,h);depth=-1;
    }
    void Reset(){target=nullptr;frame.Reset();depth=-1;}
    bool Active()const{return target!=nullptr;}
    template<class S> bool Matches(const S &out)const{return target&&target==out.surface;}
    template<class S> NativeUiRect Clip(const S &out,NativeUiRect rect)const
    {
        rect=UiIntersect(rect,{0,0,out.w(),out.h()});
        rect.x+=out.region.x;rect.y+=out.region.y;
        return UiIntersect(rect,{0,0,int(frame.width),int(frame.height)});
    }
    template<class S> bool Solid(const S &out,int x,int y,int w,int h,uint8_t col,bool blend=false)
    {
        if(!Matches(out))return false;
        const auto rect=Clip(out,{x,y,w,h});
        if(!rect.Empty())frame.Add({rect,blend?NativeUiOp::BlendSolid:NativeUiOp::Solid,col,0,0,depth});
        return true;
    }
    template<class S,class Pixel> bool Pixels(const S &out,int x,int y,int w,int h,bool blend,Pixel pixel)
    {
        if(!Matches(out))return false;
        const auto rect=Clip(out,{x,y,w,h});
        const int ox=rect.x-out.region.x-x,oy=rect.y-out.region.y-y;
        frame.Pixels(rect,blend?NativeUiOp::BlendPixels:NativeUiOp::Pixels,depth,
            [&](int px,int py){return pixel(px+ox,py+oy);});
        return true;
    }
    template<class S> bool Map(const S &out,int x,int y,int w,int h,const uint8_t *table)
    {
        if(!Matches(out))return false;
        frame.Map(Clip(out,{x,y,w,h}),table,depth);return true;
    }
    template<class S> bool Zoom2x(const S &out, int offsetX, int w, int h)
    {
        if (!Matches(out))
            return false;
        const auto rect = Clip(out, {offsetX, 0, w, h});
        if (rect.Empty())
            return true;
        // The native in-place zoom duplicates from the bottom right. An odd
        // destination leaves the first pixel or row single rather than last.
        const int x = rect.x - out.region.x - offsetX + (w & 1);
        const int y = rect.y - out.region.y + (h & 1);
        frame.AddCopy({rect, NativeUiOp::Zoom2x,
            unsigned(out.region.x + NativeUiZoomSample(x, 0)),
            unsigned(out.region.y + NativeUiZoomSample(y, 0)),
            unsigned((x & 1) | ((y & 1) << 1)), depth});
        return true;
    }
    template<class S> bool Copy(const S &out,int x,int y,int w,int h,int sx,int sy,bool skipZero=false)
    {
        if(!Matches(out))return false;
        const auto rect=Clip(out,{x,y,w,h});
        if(rect.Empty())return true;
        sx+=rect.x-out.region.x-x;sy+=rect.y-out.region.y-y;
        if(sx<0||sy<0||sx+rect.w>int(frame.width)||sy+rect.h>int(frame.height))frame.failed=true;
        else frame.AddCopy({rect,NativeUiOp::Copy,uint32_t(sx),uint32_t(sy),unsigned(skipZero),depth});
        return true;
    }
};
inline NativeUiCaptureState NativeUiCapture;
} // namespace devilution::first_person
