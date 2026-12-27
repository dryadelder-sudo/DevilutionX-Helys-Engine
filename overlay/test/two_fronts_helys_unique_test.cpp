#include "two_fronts/helys_unique.hpp"
#include "two_fronts/firearm_trace.hpp"
#include <cassert>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace devilution::two_fronts;
std::vector<std::string> Split(const std::string &line){
    std::istringstream input(line);
    std::vector<std::string> out;std::string value;
    while(std::getline(input,value,'\t'))out.push_back(value);
    return out;
}
int main(){
    static_assert(HelysUniqueDropDenominator==10000&&HelysUniqueCooldownPercent==80);
    unsigned wins=0;for(unsigned r=0;r<HelysUniqueDropDenominator;++r)wins+=HelysUniqueDropRoll(r);
    assert(wins==1);
    // 0 is rejected for a non-power-of-two denominator, 10000 wins.
    unsigned calls=0;
    assert(HelysUniqueRandomBelow(10000,[&](){return calls++==0?uint32_t(0):uint32_t(10000);})==0&&calls==2);
    std::ifstream base("assets/txtdata/items/two_fronts_sono.tsv"),unique("assets/txtdata/items/two_fronts_unique.tsv");
    std::string a,b;assert(std::getline(base,a)&&std::getline(unique,b));
    std::set<std::string> names;
    for(unsigned i=0;i<WeaponCount;++i){
        assert(std::getline(base,a)&&std::getline(unique,b));
        auto x=Split(a),y=Split(b);
        assert(x.size()==23&&y.size()==23&&x[6]==y[2]&&y[0]==HelysUniqueNames[i]&&names.insert(y[0]).second);
        assert(HelysUniqueMapping(static_cast<StarterItem>(i))==21000+int(i));
        const std::array<std::string_view,6> powers={"TF_ANNIHILATION","TF_PRECISION","TF_OVERDRIVE","TF_SIPHON","TF_ASCENSION","TF_TRINITY"};
        for(unsigned j=0;j<6;++j)assert(y[5+3*j]==powers[j]);
    }
    assert(!std::getline(base,a));
    unsigned regular=0,rare=0;
    for(unsigned i=0;i<10000;++i){regular+=UniqueDropSeries(i)==UniqueSeries::Standard;rare+=UniqueDropSeries(i)==UniqueSeries::SuperRare;}
    assert(regular==500&&rare==1);
    for(unsigned i=0;i<WeaponCount;++i){
        assert(std::getline(unique,b));auto y=Split(b);
        assert(y.size()==23&&y[0]==HelysStandardNames[i]&&names.insert(y[0]).second);
        assert(HelysUniqueMapping(static_cast<StarterItem>(i),UniqueSeries::Standard)==21015+int(i));
        for(unsigned j=0;j<6;++j)assert(y[6+3*j]=="1"&&y[7+3*j]=="1");
    }
    assert(!std::getline(unique,b));
    static_assert(UniqueProfile(UniqueSeries::Standard).damage==100&&UniqueProfile(UniqueSeries::Standard).flat==30&&UniqueProfile(UniqueSeries::Standard).cooldown==30);
    static_assert(UniqueDamageMultiplier(false)==2&&UniqueDamageMultiplier(true)==6);
    FirearmClock regularClock;int regularMana=10000*ManaUnit;unsigned regularShots=0;
    for(unsigned t=0;t<=1000;t+=50){
        if(t)regularClock.Advance(50);
        for(unsigned n=0;n<4&&regularClock.Ready();++n)
            assert(regularClock.Tick(0,false,true,StarterItem::Gatling,4,true,regularMana,[&](auto &){++regularShots;return true;},0,true,30));
    }
    assert(regularShots==15);
    PsionicRegeneration normalRegen;int normalMp=0;normalRegen.Tick(1000,false,25,100*ManaUnit,normalMp,0,1,125);assert(normalMp==80);
    for(auto path:{"assets/txtdata/items/unique_itemdat.tsv","mods/hf/txtdata/items/unique_itemdat.tsv"}){
        std::ifstream f(path);unsigned count=0;while(std::getline(f,a))++count;assert(count>0&&count-1<=128&&count-1+2*WeaponCount<=255);
    }
    assert(HelysUniqueHitChance(200)==95&&HelysUniqueHitChance(0)==5);
    FirearmClock clock;int mana=10000*ManaUnit;unsigned fired=0;
    for(unsigned t=0;t<=1000;t+=50){
        if(t)clock.Advance(50);
        for(unsigned shot=0;shot<4&&clock.Ready();++shot)
            assert(clock.Tick(0,false,true,StarterItem::Gatling,4,true,mana,[&](auto &){++fired;return true;},0,true));
    }
    assert(fired==51&&mana==(10000-51)*ManaUnit);
    clock.Advance(1000);clock.Advance(50); // idle clears carry; no stored volley
    assert(clock.Tick(0,false,true,StarterItem::Gatling,4,true,mana,[&](auto &){++fired;return true;},0,true));
    assert(!clock.Ready());
    PsionicRegeneration regen;int mp=0;regen.Tick(1000,false,25,100*ManaUnit,mp,0,6);assert(mp==6*ManaUnit);
    auto classify=[](int x,int y){if(y!=0)return ImpactKind::None;if(x==5)return ImpactKind::Wall;if(x==2||x==4||x==6)return ImpactKind::Monster;return ImpactKind::None;};
    std::vector<int> hits;
    auto visit=[&](const Impact &i){hits.push_back(i.x);return true;};
    auto terminal=TraceTileImpacts(0,0,8,0,classify,visit);
    assert((hits==std::vector<int>{2,4})&&terminal.kind==ImpactKind::Wall&&terminal.x==5);
    hits.clear();terminal=TraceRayImpacts(AimRay{.5,.5,1,0,1,0,true,8},classify,visit);
    assert((hits==std::vector<int>{2,4})&&terminal.kind==ImpactKind::Wall&&terminal.x==5);
    // Corner probes must never count off-ray monsters.
    hits.clear();auto diagonal=[](int x,int y){if(x==1&&y==0)return ImpactKind::Monster;return ImpactKind::None;};
    TraceRayImpacts(AimRay{.5,.5,1,1,1,0,true,4},diagonal,visit);
    assert(hits.empty());
}
