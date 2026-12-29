#pragma once
#include "engine/render/first_person_scene.hpp"
#include <cstring>
namespace devilution::first_person {

class PackedImageCache {
public:
    uint64_t hits = 0, misses = 0;

    void Append(const OwnedIndexedImage &image, std::vector<uint32_t> &words)
    {
        const auto range = images_.equal_range(image.fingerprint);
        for (auto it = range.first; it != range.second; ++it) {
            const auto &entry = it->second;
            if (entry.width == image.width && entry.height == image.height && entry.pixels == image.pixels) {
                ++hits;
                words.insert(words.end(), entry.packed.begin(), entry.packed.end());
                return;
            }
        }

        ++misses;
        const size_t start = words.size();
        words.resize(start + (image.pixels.size() + 3) / 4, 0);
        for (size_t i = 0; i < image.pixels.size(); ++i)
            words[start + i / 4] |= uint32_t(image.pixels[i]) << ((i % 4) * 8);

        constexpr size_t MaxBytes = 16U * 1024U * 1024U;
        const size_t bytes = image.pixels.size() + (words.size() - start) * sizeof(uint32_t);
        if (bytes > MaxBytes)
            return;
        if (bytes > MaxBytes - bytes_ || images_.size() >= 4096) {
            images_.clear();
            bytes_ = 0;
        }
        images_.emplace(image.fingerprint, Entry { image.width, image.height, image.pixels,
            std::vector<uint32_t>(words.begin() + start, words.end()) });
        bytes_ += bytes;
    }

private:
    struct Entry {
        int width, height;
        std::vector<uint8_t> pixels;
        std::vector<uint32_t> packed;
    };
    size_t bytes_ = 0;
    std::multimap<uint64_t, Entry> images_;
};

// Append-only for a renderer lifetime. Frame-local IDs are translated lazily.
class ResidentAtlasFull : public std::runtime_error {
public:
    ResidentAtlasFull() : std::runtime_error("Resident material atlas full") {}
};

class ResidentWorldMaterials {
public:
    static constexpr size_t Slots = 4096;
    static constexpr size_t Table = 260 + 256 * 256 + SourceLightWords;
    static constexpr size_t Pixels = Table + Slots * 3;
    static constexpr size_t MaxIndexWords = 3U * 1024U * 1024U;
    static constexpr size_t RawBase = Pixels + MaxIndexWords;
    static constexpr size_t MaxRawWords = 2U * 1024U * 1024U;
    static constexpr size_t BillboardBase = RawBase + MaxRawWords;
    static constexpr size_t BillboardSlots = 8192;
    static constexpr size_t BillboardStride = 8;
    static constexpr size_t BillboardOrder = BillboardBase + BillboardSlots * BillboardStride;
    static constexpr size_t UiBase = BillboardOrder + BillboardSlots;
    uint64_t hits = 0, misses = 0;
    std::vector<uint32_t> texels, raw;

    using RegionKey = std::tuple<uint64_t, unsigned, unsigned, unsigned, unsigned, unsigned>;
    std::map<RegionKey, uint32_t> rawRegions;

    uint32_t AddRaw(const uint32_t *pixels, size_t count)
    {
        if (count > MaxRawWords) return NoMaterial;
        uint64_t hash = 14695981039346656037ULL;
        for (size_t i = 0; i < count; ++i) {
            hash ^= pixels[i];
            hash *= 1099511628211ULL;
        }
        const auto range = rawLookup_.equal_range(hash);
        for (auto it = range.first; it != range.second; ++it) {
            const auto [start, size] = it->second;
            if (size == count && std::equal(raw.begin() + start, raw.begin() + start + count, pixels))
                return uint32_t(RawBase + start);
        }
        if (count > MaxRawWords - raw.size() || rawLookup_.size() >= 8192) return NoMaterial;
        const auto offset = raw.size();
        raw.insert(raw.end(), pixels, pixels + count);
        rawLookup_.emplace(hash, std::make_pair(offset, count));
        return uint32_t(RawBase + offset);
    }
    std::vector<std::array<uint32_t, 3>> records;
    uint64_t sourceGeneration = 0;
    std::vector<MaterialId> sourceIds;

    MaterialId Add(const OwnedIndexedImage &image)
    {
        const auto range = lookup_.equal_range(image.fingerprint);
        for (auto it = range.first; it != range.second; ++it) {
            const auto id = it->second;
            const auto &record = records[id];
            if (record[1] == unsigned(image.width) && record[2] == unsigned(image.height)
                && sources_[id] == image.pixels) {
                ++hits;
                return id;
            }
        }
        const size_t count = (image.pixels.size() + 3) / 4;
        if (records.size() >= Slots || count > MaxIndexWords - texels.size())
            throw ResidentAtlasFull();
        ++misses;
        const auto id = static_cast<MaterialId>(records.size());
        const size_t offset = texels.size();
        records.push_back({ uint32_t(Pixels + offset), uint32_t(image.width), uint32_t(image.height) });
        sources_.push_back(image.pixels);
        lookup_.emplace(image.fingerprint, id);
        texels.resize(offset + count, 0);
        for (size_t i = 0; i < image.pixels.size(); ++i)
            texels[offset + i / 4] |= uint32_t(image.pixels[i]) << ((i % 4) * 8);
        return id;
    }

private:
    std::multimap<uint64_t, MaterialId> lookup_;
    std::multimap<uint64_t, std::pair<size_t,size_t>> rawLookup_;
    std::vector<std::vector<uint8_t>> sources_;
};

// Single bounded std430 storage buffer, original 8-bit texels packed four
// per uint. No RGBA texture expansion, bindless indexing or optional features.
// Header: light levels, material table offset, sky index, reserved.
// Palette: 256 packed RGB words; lighting: 256 uints per native light row.
// Material record: texel word offset, width, height; zero width = not uploaded.
struct WorldMaterialData {
    std::vector<uint32_t> words, uiWords;
    size_t RequiredWords() const
    {
        return resident ? ResidentWorldMaterials::UiBase + uiWords.size() : words.size();
    }
    size_t PayloadWords() const
    {
        return words.size() + (resident ? resident->texels.size() + resident->raw.size() + uiWords.size() : 0);
    }
    uint32_t AppendRaw(const uint32_t *pixels, size_t count)
    {
        const auto offset = resident->AddRaw(pixels, count);
        if (offset != NoMaterial) return offset;
        if (count > MaxWords - RequiredWords()) throw std::runtime_error("Direct UI asset budget");
        const auto transient = uint32_t(RequiredWords());
        uiWords.insert(uiWords.end(), pixels, pixels + count);
        return transient;
    }
    size_t uploaded=0;
    ResidentWorldMaterials *resident = nullptr;
    std::vector<MaterialId> frameIds;
    std::map<uint32_t,uint32_t> frameRowAddresses;
    static constexpr uint32_t Palette=4, Light=260;
    static constexpr size_t MaxWords=20U*1024U*1024U;
    void Init(const SceneFrame &scene, ResidentWorldMaterials *atlas = nullptr)
    {
        if(scene.lighting.empty()||scene.lighting.size()>256||scene.materials.Images().size()>65536)
            throw std::runtime_error("Invalid indexed material tables");
        resident = atlas;
        const size_t table = resident ? ResidentWorldMaterials::Table : Light + scene.lighting.size() * 256 + SourceLightWords;
        words.assign(resident ? ResidentWorldMaterials::Pixels : table + scene.materials.Images().size() * 3, 0);
        if (resident) {
            if (scene.materialGeneration != 0) {
                if (resident->sourceGeneration != scene.materialGeneration) {
                    resident->sourceIds.clear();
                    resident->sourceGeneration = scene.materialGeneration;
                }
                resident->sourceIds.resize(scene.materials.Images().size(), NoMaterial);
            } else {
                frameIds.assign(scene.materials.Images().size(), NoMaterial);
            }
        }
        uploaded=0;frameRowAddresses.clear();
        words[0]=uint32_t(scene.lighting.size());words[1]=uint32_t(table);words[2]=scene.skyColor;
        for(size_t i=0;i<256;++i) {
            const auto &rgb=scene.palette[i];
            words[Palette+i]=uint32_t(rgb[0])|(uint32_t(rgb[1])<<8)|(uint32_t(rgb[2])<<16);
        }
        for(size_t l=0;l<scene.lighting.size();++l)
            for(size_t i=0;i<256;++i)words[Light+l*256+i]=scene.lighting[l][i];
        const auto& field=scene.sourceLight;
        if(field.Valid()) {
            const size_t base=table-SourceLightWords;
            const auto bits=[](float f){uint32_t v;std::memcpy(&v,&f,4);return v;};
            words[base]=uint32_t(field.width);words[base+1]=uint32_t(field.height);
            words[base+2]=uint32_t(field.levels);words[base+3]=field.town?1U:0U;
            words[base+4]=bits(field.phase);words[base+5]=uint32_t(field.lamps.size());
            for(size_t i=0;i<field.grid.size();++i)words[base+SourceLightHeader+i]=field.grid[i];
            size_t addr=base+SourceLightHeader+SourceLightGridWords;
            for(const auto& l:field.lamps) {
                for(float v:{l.x,l.y,l.z,l.power,l.reach,l.normalX,l.normalY,l.visibilityReady?1.f:0.f})words[addr++]=bits(v);
                for(float distance:l.visibility)words[addr++]=bits(distance);
            }
            addr=base+SourceLightHeader+SourceLightGridWords+SourceLampLimit*SourceLampStride;
            for(size_t row=0;row<4;++row)for(size_t i=0;i<256;++i)
                words[addr+row*256+i]=field.warmReady?field.warm[row][i]:uint32_t(i);
        }
    }
    MaterialId Add(const SceneFrame &scene,MaterialId id, PackedImageCache *cache = nullptr)
    {
        if (id == NoMaterial) return id;
        auto &ids = resident && scene.materialGeneration != 0 ? resident->sourceIds : frameIds;
        if (resident && ids.at(id) != NoMaterial) return ids[id];
        const auto &m = scene.materials.Get(id);
        if(!SceneMaterials::IsValidImage(m.pixels.data(),m.width,m.height)||
            size_t(m.width)*m.height!=m.pixels.size())
            throw std::runtime_error("Invalid indexed image");
        if (resident) return ids[id] = resident->Add(m);
        const size_t record = words[1] + size_t(id) * 3;
        if (words.at(record + 1)) return id;
        const size_t count=(m.pixels.size()+3)/4;
        if(count>MaxWords||words.size()>MaxWords-count)
            throw std::runtime_error("Indexed material buffer budget");
        const size_t offset=words.size();
        words[record]=uint32_t(offset);
        words[record+1]=uint32_t(m.width);words[record+2]=uint32_t(m.height);
        if (cache != nullptr) {
            cache->Append(m, words);
        } else {
            words.resize(offset+count,0);
            for(size_t i=0;i<m.pixels.size();++i)
                words[offset+i/4]|=uint32_t(m.pixels[i])<<((i%4)*8);
        }
        ++uploaded;
        return id;
    }

    uint32_t AddSourceRows(const SceneFrame& scene,uint32_t rowSet)
    {
        if(rowSet==NoMaterial)return NoMaterial;
        const auto found=frameRowAddresses.find(rowSet);
        if(found!=frameRowAddresses.end())return found->second;
        const auto& ids=scene.sourceRowSets.at(rowSet);
        if(ids.empty()||ids.size()>32)throw std::runtime_error("Invalid source row set");
        std::vector<uint32_t> record{uint32_t(ids.size())};
        for(auto id:ids)record.push_back(Add(scene,id));
        uint32_t address;
        if(resident)address=AppendRaw(record.data(),record.size());
        else {
            if(record.size()>MaxWords-words.size())throw std::runtime_error("Source row table budget");
            address=uint32_t(words.size());words.insert(words.end(),record.begin(),record.end());
        }
        frameRowAddresses.emplace(rowSet,address);
        return address;
    }
    void FinishResident()
    {
        if (!resident) return;
        auto out = words.begin() + ResidentWorldMaterials::Table;
        for (const auto &record : resident->records)
            out = std::copy(record.begin(), record.end(), out);

    }
    // Host contract check for packed bytes; the actual shader samples on GPU.
    uint8_t Texel(MaterialId id,unsigned x,unsigned y)const
    {
        const size_t r=words.at(1)+size_t(id)*3;
        const auto width=words.at(r+1),height=words.at(r+2);
        if(x>=width||y>=height)throw std::runtime_error("Indexed texel bounds");
        const size_t i=size_t(y)*width+x;
        const auto offset = words.at(r) + i / 4;
        const auto packed = resident ? resident->texels.at(offset - ResidentWorldMaterials::Pixels) : words.at(offset);
        return uint8_t(packed >> ((i % 4) * 8));
    }
};
} // namespace devilution::first_person
