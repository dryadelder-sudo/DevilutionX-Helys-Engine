// Helys: test the actual native TSV field tokenizer on both missile tables.
// A trailing empty column is significant; whitespace trimming is not allowed.
#include "data/parser.hpp"

#include <array>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using Row = std::vector<std::string_view>;

void Require(bool condition, const std::string &message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void CheckTable(const std::string &path, const Row &header, size_t stockRows, bool sprites)
{
    std::ifstream input(path, std::ios::binary);
    Require(input.is_open(), "Cannot open " + path);
    const std::string data { std::istreambuf_iterator<char>(input), {} };
    const char *cursor = data.data();
    const char *end = cursor + data.size();
    std::vector<Row> rows;
    while (cursor != end) {
        Row row;
        devilution::GetFieldResult result;
        do {
            result = devilution::GetNextField(cursor, end);
            Require(result.next > cursor, path + ": malformed field terminator");
            cursor = result.next;
            row.push_back(result.value);
        } while (!result.endOfRecord());
        Require(result.status != devilution::GetFieldResult::Status::BadRecordTerminator
                && result.status != devilution::GetFieldResult::Status::FileTruncated,
            path + ": invalid line terminator");
        Require(row.size() == header.size(), path + ": row " + std::to_string(rows.size()+1)
            + " expected " + std::to_string(header.size()) + " columns, found " + std::to_string(row.size()));
        rows.push_back(std::move(row));
    }
    Require(rows.size() == 1 + stockRows + 5, path + ": unexpected row count");
    Require(rows.front() == header, path + ": unexpected columns");
    constexpr std::array<std::string_view, 5> Ids { "TfLaser", "TfPlasma", "TfResonance", "TfGravity", "TfConventional" };
    for (size_t i = 0; i < Ids.size(); ++i) {
        const auto &row = rows[stockRows + 1 + i];
        Require(row[0] == Ids[i], path + ": unstable projectile order");
        if (sprites) {
            Require(row[3] == "tf_impact" + std::to_string(i), path + ": wrong sprite mapping");
            Require(row[4] == "1" && row[5].empty(), path + ": invalid sprite metadata");
        } else {
            Require(row[1] == "AddArrow" && row[2] == "ProcessArrow" && row[3].empty() && row[4].empty()
                    && row[5] == Ids[i] && row[6] == "Physical,Arrow" && row[7] == "Blockable",
                path + ": invalid projectile metadata");
        }
    }
    if (!sprites) {
        // Both stock tail rows have an intentionally empty movementDistribution field.
        Require(rows[stockRows][7].empty(), path + ": stock tail movement distribution changed");
    }
}
} // namespace

int main(int argc, char **argv)
{
    const std::string root = argc > 1 ? argv[1] : ".";
    const Row missileHeader { "id", "addFn", "processFn", "castSound", "hitSound", "graphic", "flags", "movementDistribution" };
    const Row spriteHeader { "id", "width", "width2", "name", "numFrames", "flags", "frameDelay", "frameLength" };
    try {
        CheckTable(root + "/assets/txtdata/missiles/misdat.tsv", missileHeader, 68, false);
        CheckTable(root + "/mods/hf/txtdata/missiles/misdat.tsv", missileHeader, 108, false);
        CheckTable(root + "/assets/txtdata/missiles/missile_sprites.tsv", spriteHeader, 46, true);
        CheckTable(root + "/mods/hf/txtdata/missiles/missile_sprites.tsv", spriteHeader, 59, true);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Base/Hellfire missile and sprite TSV native tokenizer contracts passed\n";
    return 0;
}
