#include "controls/touch/renderers.h"
#include "engine/render/presentation_io.hpp"
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
#include <cstring>
#include <stdexcept>
#include "engine/render/first_person_direct_contract.hpp"
#endif

#ifdef USE_SDL3
#include <SDL3/SDL_surface.h>
#else
#include <SDL.h>
#endif

#include "control/control.hpp"
#include "cursor.h"
#include "diablo.h"
#include "doom.h"
#include "engine/events.hpp"
#include "engine/render/clx_render.hpp"
#include "engine/render/primitive_render.hpp"
#include "game_mode.hpp"
#include "init.hpp"
#include "inv.h"
#include "levels/gendung.h"
#include "minitext.h"
#include "panels/quest_log.hpp"
#include "panels/ui_panels.hpp"
#include "qol/stash.h"
#include "stores.h"
#include "towners.h"
#include "utils/sdl_compat.h"
#include "utils/sdl_geometry.h"
#include "utils/sdl_wrap.h"

namespace devilution {

namespace {

VirtualGamepadRenderer Renderer(&VirtualGamepadState);

VirtualGamepadButtonType GetAttackButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_ATTACKDOWN : GAMEPAD_ATTACK;
}

VirtualGamepadButtonType GetTalkButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_TALKDOWN : GAMEPAD_TALK;
}

VirtualGamepadButtonType GetItemButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_ITEMDOWN : GAMEPAD_ITEM;
}

VirtualGamepadButtonType GetObjectButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_OBJECTDOWN : GAMEPAD_OBJECT;
}

VirtualGamepadButtonType GetCastButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_CASTSPELLDOWN : GAMEPAD_CASTSPELL;
}

VirtualGamepadButtonType GetBackButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_BACKDOWN : GAMEPAD_BACK;
}

VirtualGamepadButtonType GetBlankButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_BLANKDOWN : GAMEPAD_BLANK;
}

VirtualGamepadButtonType GetPotionButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_POTIONDOWN : GAMEPAD_POTION;
}

VirtualGamepadButtonType GetApplyButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_APPLYDOWN : GAMEPAD_APPLY;
}

VirtualGamepadButtonType GetEquipButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_EQUIPDOWN : GAMEPAD_EQUIP;
}

VirtualGamepadButtonType GetDropButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_DROPDOWN : GAMEPAD_DROP;
}

VirtualGamepadButtonType GetStairsButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_STAIRSDOWN : GAMEPAD_STAIRS;
}

VirtualGamepadButtonType GetStandButtonType(bool isPressed)
{
	return isPressed ? GAMEPAD_STANDDOWN : GAMEPAD_STAND;
}

void LoadButtonArt(ButtonTexture *buttonArt)
{
	constexpr unsigned Sprites = 13;
	constexpr unsigned Frames = 2;
	buttonArt->surface.reset(LoadPNG("ui_art\\button.png"));
	if (buttonArt->surface == nullptr)
		return;

	buttonArt->numSprites = Sprites;
	buttonArt->numFrames = Frames;
}

void LoadPotionArt(ButtonTexture *potionArt)
{
	const item_cursor_graphic potionGraphics[] {
		ICURS_POTION_OF_HEALING,
		ICURS_POTION_OF_MANA,
		ICURS_POTION_OF_REJUVENATION,
		ICURS_POTION_OF_FULL_HEALING,
		ICURS_POTION_OF_FULL_MANA,
		ICURS_POTION_OF_FULL_REJUVENATION,
		ICURS_ARENA_POTION,
		ICURS_SCROLL_OF
	};

	const int potionFrame = static_cast<int>(CURSOR_FIRSTITEM) + static_cast<int>(ICURS_POTION_OF_HEALING);
	const Size potionSize = GetInvItemSize(potionFrame);

	auto surface = SDLWrap::CreateRGBSurfaceWithFormat(
	    /*flags=*/0,
	    /*width=*/potionSize.width,
	    /*height=*/potionSize.height * sizeof(potionGraphics),
	    /*depth=*/8,
	    SDL_PIXELFORMAT_INDEX8);

	auto palette = SDLWrap::AllocPalette();
	if (!SDLC_SetSurfaceAndPaletteColors(surface.get(), palette.get(), logical_palette.data(), 0, 256))
		ErrSdl();

#ifdef USE_SDL3
	const Uint32 bgColor = SDL_MapRGB(SDL_GetPixelFormatDetails(surface->format), SDL_GetSurfacePalette(&*surface), logical_palette[1].r, logical_palette[1].g, logical_palette[1].b);
	if (!SDL_FillSurfaceRect(surface.get(), nullptr, bgColor)) ErrSdl();
	if (!SDL_SetSurfaceColorKey(surface.get(), true, bgColor)) ErrSdl();
#else
	const Uint32 bgColor = SDL_MapRGB(surface->format, logical_palette[1].r, logical_palette[1].g, logical_palette[1].b);
	if (SDL_FillRect(surface.get(), nullptr, bgColor) < 0)
		ErrSdl();
	if (SDL_SetColorKey(surface.get(), SDL_TRUE, bgColor) < 0)
		ErrSdl();
#endif

	Point position { 0, 0 };
	for (const item_cursor_graphic graphic : potionGraphics) {
		const int cursorID = static_cast<int>(CURSOR_FIRSTITEM) + graphic;
		position.y += potionSize.height;
		ClxDraw(Surface(surface.get()), position, GetInvItemSprite(cursorID));
	}

	potionArt->numFrames = sizeof(potionGraphics);

	potionArt->surface.reset(
#ifdef USE_SDL3
	    SDL_ConvertSurface(surface.get(), SDL_PIXELFORMAT_ARGB8888)
#else
	    SDL_ConvertSurfaceFormat(surface.get(), SDL_PIXELFORMAT_ARGB8888, 0)
#endif
	);
}

bool InteractsWithCharButton(Point point)
{
	const Player &myPlayer = *MyPlayer;
	if (myPlayer._pStatPts == 0)
		return false;
	for (auto attribute : enum_values<CharacterAttribute>()) {
		if (myPlayer.GetBaseAttributeValue(attribute) >= myPlayer.GetMaximumAttributeValue(attribute))
			continue;
		auto buttonId = static_cast<size_t>(attribute);
		Rectangle button = CharPanelButtonRect[buttonId];
		button.position = GetPanelPosition(UiPanels::Character, button.position);
		if (button.contains(point)) {
			return true;
		}
	}
	return false;
}

} // namespace

Size ButtonTexture::size() const
{
	int w, h;
	if (surface != nullptr) {
		w = surface->w;
		h = surface->h;
	} else {
#ifdef USE_SDL3
		float fw, fh;
		SDL_GetTextureSize(texture.get(), &fw, &fh);
		w = fw;
		h = fh;
#else
		SDL_QueryTexture(texture.get(), /*format=*/nullptr, /*access=*/nullptr, &w, &h);
#endif
	}
	w /= numSprites;
	h /= numFrames;
	return Size { w, h };
}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
const std::vector<uint32_t> &ButtonTexture::DirectPixels() const
{
    if(!directPixels.empty())return directPixels;
    if(!surface||surface->w<=0||surface->h<=0||
        uint64_t(surface->w)*surface->h>4000000)
        throw std::runtime_error("Invalid direct touch art");
#ifdef USE_SDL3
    SDLSurfaceUniquePtr image(SDL_ConvertSurface(surface.get(),SDL_PIXELFORMAT_RGBA32));
#else
    SDLSurfaceUniquePtr image(SDL_ConvertSurfaceFormat(surface.get(),SDL_PIXELFORMAT_RGBA32,0));
#endif
    if(!image)throw std::runtime_error("Direct touch asset conversion failed");
    Uint32 key=0;
#ifdef USE_SDL3
    const bool keyed=SDL_GetSurfaceColorKey(image.get(),&key);
    if(!SDL_LockSurface(image.get()))throw std::runtime_error("Direct touch asset lock failed");
#else
    const bool keyed=SDL_GetColorKey(image.get(),&key)==0;
    if(SDL_LockSurface(image.get())<0)throw std::runtime_error("Direct touch asset lock failed");
#endif
    struct Unlock { SDL_Surface *s; ~Unlock(){SDL_UnlockSurface(s);} } unlock{image.get()};
    std::vector<uint32_t> pixels(size_t(image->w)*image->h);
    for(int y=0;y<image->h;++y) {
        const auto *row=static_cast<const uint8_t *>(image->pixels)+size_t(y)*image->pitch;
        for(int x=0;x<image->w;++x) {
            const auto *p=row+size_t(x)*4;
            uint32_t pixel;std::memcpy(&pixel,p,sizeof(pixel));
            pixels[size_t(y)*image->w+x]=keyed&&pixel==key?0:
                first_person::DirectPremultiply(p[0],p[1],p[2],p[3]);
        }
    }
    directPixels=std::move(pixels);
    static uint64_t nextDirectPixelsGeneration = 0;
    directPixelsGeneration = ++nextDirectPixelsGeneration;
    return directPixels;
}
#endif

void RenderVirtualGamepad(SDL_Renderer *renderer)
{
	if (!gbRunGame)
		return;

	const RenderFunction renderFunction = [renderer](const ButtonTexture &art, SDL_Rect *src, SDL_Rect *dst) {
		if (art.texture == nullptr)
			return;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlTouchTexture);
#endif

#ifdef USE_SDL3
		SDL_FRect fsrc, fdst;
		SDL_RectToFRect(src, &fsrc);
		SDL_RectToFRect(dst, &fdst);
		if (!SDL_RenderTexture(renderer, art.texture.get(), &fsrc, &fdst)) ErrSdl();
#else
		if (SDL_RenderCopy(renderer, art.texture.get(), src, dst) <= -1) ErrSdl();
#endif
	};

	Renderer.Render(renderFunction);
}

void RenderVirtualGamepad(SDL_Surface *surface)
{
	if (!gbRunGame)
		return;

	const RenderFunction renderFunction = [surface](const ButtonTexture &art, SDL_Rect *src, SDL_Rect *dst) {
		if (art.surface == nullptr)
			return;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlTouchSurface,
            dst ? first_person::PresentationPayload(dst->w, dst->h, 4) : 0);
#endif

#ifdef USE_SDL3
		if (!SDL_BlitSurfaceScaled(art.surface.get(), src, surface, dst, SDL_SCALEMODE_LINEAR))
#else
		if (SDL_BlitScaled(art.surface.get(), src, surface, dst) <= -1)
#endif
			ErrSdl();
	};

	Renderer.Render(renderFunction);
}

void VisitVirtualGamepadArt(const RenderFunction &draw)
{
	if (gbRunGame)
		Renderer.Render(draw);
}

bool RenderVirtualGamepadOverlay(SDL_Surface *surface)
{
    if(!gbRunGame)return true;
    bool ok=true;
    const RenderFunction draw=[&](const ButtonTexture &art,SDL_Rect *src,SDL_Rect *dst) {
        if(!art.surface){ok=false;return;}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlTouchSurface,
            dst ? first_person::PresentationPayload(dst->w, dst->h, 4) : 0);
#endif
#ifdef USE_SDL3
        if(!SDL_BlitSurfaceScaled(art.surface.get(),src,surface,dst,SDL_SCALEMODE_LINEAR))ok=false;
#else
        if(SDL_BlitScaled(art.surface.get(),src,surface,dst)<0)ok=false;
#endif
    };
    Renderer.Render(draw);
    return ok;
}

void VirtualGamepadRenderer::LoadArt()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	buttonArt.directPixels.clear();potionArt.directPixels.clear();
#endif
	menuPanelRenderer.LoadArt();
	directionPadRenderer.LoadArt();
	LoadButtonArt(&buttonArt);
	LoadPotionArt(&potionArt);
}

void VirtualMenuPanelRenderer::LoadArt()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	menuArt.directPixels.clear();menuArtLevelUp.directPixels.clear();
#endif
	menuArt.surface.reset(LoadPNG("ui_art\\menu.png"));
	menuArtLevelUp.surface.reset(LoadPNG("ui_art\\menu-levelup.png"));
}

void VirtualDirectionPadRenderer::LoadArt()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
	padArt.directPixels.clear();knobArt.directPixels.clear();
#endif
	padArt.surface.reset(LoadPNG("ui_art\\directions.png"));
	knobArt.surface.reset(LoadPNG("ui_art\\directions2.png"));
}

void VirtualGamepadRenderer::Render(RenderFunction renderFunction)
{
	if (CurrentEventHandler == DisableInputEventHandler)
		return;

	primaryActionButtonRenderer.Render(renderFunction, buttonArt);
	secondaryActionButtonRenderer.Render(renderFunction, buttonArt);
	spellActionButtonRenderer.Render(renderFunction, buttonArt);
	cancelButtonRenderer.Render(renderFunction, buttonArt);
	healthButtonRenderer.Render(renderFunction, buttonArt);
	manaButtonRenderer.Render(renderFunction, buttonArt);

	healthButtonRenderer.RenderPotion(renderFunction, potionArt);
	manaButtonRenderer.RenderPotion(renderFunction, potionArt);

	if (leveltype != DTYPE_TOWN)
		standButtonRenderer.Render(renderFunction, buttonArt);
	directionPadRenderer.Render(renderFunction);
	menuPanelRenderer.Render(renderFunction);
}

void VirtualMenuPanelRenderer::Render(RenderFunction renderFunction)
{
	const int x = virtualMenuPanel->area.position.x;
	const int y = virtualMenuPanel->area.position.y;
	const int width = virtualMenuPanel->area.size.width;
	const int height = virtualMenuPanel->area.size.height;
	SDL_Rect rect { x, y, width, height };
	renderFunction(MyPlayer->_pStatPts == 0 ? menuArt : menuArtLevelUp, nullptr, &rect);
}

void VirtualDirectionPadRenderer::Render(RenderFunction renderFunction)
{
	RenderPad(renderFunction);
	RenderKnob(renderFunction);
}

void VirtualDirectionPadRenderer::RenderPad(RenderFunction renderFunction)
{
	auto center = virtualDirectionPad->area.position;
	auto radius = virtualDirectionPad->area.radius;
	const int diameter = 2 * radius;

	const int x = center.x - radius;
	const int y = center.y - radius;
	const int width = diameter;
	const int height = diameter;
	SDL_Rect rect { x, y, width, height };
	renderFunction(padArt, nullptr, &rect);
}

void VirtualDirectionPadRenderer::RenderKnob(RenderFunction renderFunction)
{
	auto center = virtualDirectionPad->position;
	auto radius = virtualDirectionPad->area.radius / 3;
	const int diameter = 2 * radius;

	const int x = center.x - radius;
	const int y = center.y - radius;
	const int width = diameter;
	const int height = diameter;
	SDL_Rect rect { x, y, width, height };
	renderFunction(knobArt, nullptr, &rect);
}

void VirtualPadButtonRenderer::Render(RenderFunction renderFunction, const ButtonTexture &buttonArt)
{
	if (!virtualPadButton->isUsable())
		return;

	const VirtualGamepadButtonType buttonType = GetButtonType();
	const Size size = buttonArt.size();
	const auto index = static_cast<unsigned>(buttonType);
	const int xOffset = size.width * (index / buttonArt.numFrames);
	const int yOffset = size.height * (index % buttonArt.numFrames);

	auto center = virtualPadButton->area.position;
	auto radius = virtualPadButton->area.radius;
	const int diameter = 2 * radius;

	const int x = center.x - radius;
	const int y = center.y - radius;
	const int width = diameter;
	const int height = diameter;

	SDL_Rect src = MakeSdlRect(xOffset, yOffset, size.width, size.height);
	SDL_Rect dst = MakeSdlRect(x, y, width, height);
	renderFunction(buttonArt, &src, &dst);
}

void PotionButtonRenderer::RenderPotion(RenderFunction renderFunction, const ButtonTexture &potionArt)
{
	if (!virtualPadButton->isUsable())
		return;

	std::optional<VirtualGamepadPotionType> potionType = GetPotionType();
	if (potionType == std::nullopt)
		return;

	const int frame = *potionType;
	const Size size = potionArt.size();
	const int offset = size.height * frame;

	auto center = virtualPadButton->area.position;
	auto radius = virtualPadButton->area.radius * 8 / 10;
	const int diameter = 2 * radius;

	const int x = center.x - radius;
	const int y = center.y - radius;
	const int width = diameter;
	const int height = diameter;

	SDL_Rect src = MakeSdlRect(0, offset, size.width, size.height);
	SDL_Rect dst = MakeSdlRect(x, y, width, height);
	renderFunction(potionArt, &src, &dst);
}

std::optional<VirtualGamepadPotionType> PotionButtonRenderer::GetPotionType()
{
	for (const Item &item : InspectPlayer->SpdList) {
		if (item.isEmpty()) {
			continue;
		}

		if (potionType == BeltItemType::Healing) {
			if (item._iMiscId == IMISC_HEAL)
				return GAMEPAD_HEALING;
			if (item._iMiscId == IMISC_FULLHEAL)
				return GAMEPAD_FULL_HEALING;
			if (item.isScrollOf(SpellID::Healing))
				return GAMEPAD_SCROLL_OF_HEALING;
		}

		if (potionType == BeltItemType::Mana) {
			if (item._iMiscId == IMISC_MANA)
				return GAMEPAD_MANA;
			if (item._iMiscId == IMISC_FULLMANA)
				return GAMEPAD_FULL_MANA;
		}

		if (item._iMiscId == IMISC_REJUV)
			return GAMEPAD_REJUVENATION;
		if (item._iMiscId == IMISC_FULLREJUV)
			return GAMEPAD_FULL_REJUVENATION;
		if (item._iMiscId == IMISC_ARENAPOT && MyPlayer->isOnArenaLevel())
			return GAMEPAD_ARENA_POTION;
	}

	return std::nullopt;
}

VirtualGamepadButtonType StandButtonRenderer::GetButtonType()
{
	return GetStandButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType PrimaryActionButtonRenderer::GetButtonType()
{
	// NEED: Confirm surface
	if (qtextflag)
		return GetTalkButtonType(virtualPadButton->isHeld);
	if (CharFlag && InteractsWithCharButton(MousePosition))
		return GetApplyButtonType(virtualPadButton->isHeld);
	if (invflag)
		return GetInventoryButtonType();
	if (leveltype == DTYPE_TOWN)
		return GetTownButtonType();
	return GetDungeonButtonType();
}

VirtualGamepadButtonType PrimaryActionButtonRenderer::GetTownButtonType()
{
	if (IsPlayerInStore() || pcursmonst != -1)
		return GetTalkButtonType(virtualPadButton->isHeld);
	return GetBlankButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType PrimaryActionButtonRenderer::GetDungeonButtonType()
{
	if (pcursmonst != -1) {
		const Monster &monster = Monsters[pcursmonst];
		if (M_Talker(monster) || monster.talkMsg != TEXT_NONE)
			return GetTalkButtonType(virtualPadButton->isHeld);
	}
	return GetAttackButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType PrimaryActionButtonRenderer::GetInventoryButtonType()
{
	if (pcursinvitem != -1 || pcursstashitem != StashStruct::EmptyCell || pcurs > CURSOR_HAND)
		return GetItemButtonType(virtualPadButton->isHeld);
	return GetBlankButtonType(virtualPadButton->isHeld);
}

extern int pcurstrig;
extern Missile *pcursmissile;
extern quest_id pcursquest;

VirtualGamepadButtonType SecondaryActionButtonRenderer::GetButtonType()
{
	if (pcursmissile != nullptr || pcurstrig != -1 || pcursquest != Q_INVALID) {
		return GetStairsButtonType(virtualPadButton->isHeld);
	}
	if (InGameMenu() || QuestLogIsOpen || SpellbookFlag)
		return GetBlankButtonType(virtualPadButton->isHeld);
	if (ObjectUnderCursor != nullptr)
		return GetObjectButtonType(virtualPadButton->isHeld);
	if (pcursitem != -1)
		return GetItemButtonType(virtualPadButton->isHeld);
	if (invflag) {
		if (pcurs > CURSOR_HAND && pcurs < CURSOR_FIRSTITEM)
			return GetApplyButtonType(virtualPadButton->isHeld);

		if (pcursinvitem != -1) {
			const Item &item = GetInventoryItem(*MyPlayer, pcursinvitem);
			if (!item.isScroll() || !TargetsMonster(item._iSpell)) {
				if (!item.isEquipment()) {
					return GetApplyButtonType(virtualPadButton->isHeld);
				}
			}
		}
	}

	return GetBlankButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType SpellActionButtonRenderer::GetButtonType()
{
	if (!MyPlayer->HoldItem.isEmpty())
		return GetDropButtonType(virtualPadButton->isHeld);

	if (invflag && pcursinvitem != -1 && pcurs == CURSOR_HAND) {
		return GetEquipButtonType(virtualPadButton->isHeld);
	}

	if (!invflag && !InGameMenu() && !QuestLogIsOpen && !SpellbookFlag)
		return GetCastButtonType(virtualPadButton->isHeld);
	return GetBlankButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType CancelButtonRenderer::GetButtonType()
{
	if (InGameMenu())
		return GetBackButtonType(virtualPadButton->isHeld);
	if (DoomFlag || invflag || SpellbookFlag || QuestLogIsOpen || CharFlag)
		return GetBackButtonType(virtualPadButton->isHeld);
	return GetBlankButtonType(virtualPadButton->isHeld);
}

VirtualGamepadButtonType PotionButtonRenderer::GetButtonType()
{
	return GetPotionButtonType(virtualPadButton->isHeld);
}

void VirtualGamepadRenderer::UnloadArt()
{
	menuPanelRenderer.UnloadArt();
	directionPadRenderer.UnloadArt();
	buttonArt.clearSurface();
	potionArt.clearSurface();
}

void VirtualMenuPanelRenderer::UnloadArt()
{
	menuArt.clearSurface();
	menuArtLevelUp.clearSurface();
}

void VirtualDirectionPadRenderer::UnloadArt()
{
	padArt.clearSurface();
	knobArt.clearSurface();
}

void InitVirtualGamepadGFX()
{
	Renderer.LoadArt();
}

void FreeVirtualGamepadGFX()
{
	Renderer.UnloadArt();
}

void VirtualGamepadRenderer::createTextures(SDL_Renderer &renderer)
{
	menuPanelRenderer.createTextures(renderer);
	directionPadRenderer.createTextures(renderer);
	if (buttonArt.surface != nullptr && buttonArt.texture == nullptr) {
		buttonArt.texture.reset(SDL_CreateTextureFromSurface(&renderer, buttonArt.surface.get()));
#ifndef __ANDROID__
		buttonArt.surface = nullptr;
#endif
	}
	if (potionArt.surface != nullptr && potionArt.texture == nullptr) {
		potionArt.texture.reset(SDL_CreateTextureFromSurface(&renderer, potionArt.surface.get()));
#ifndef __ANDROID__
		potionArt.surface = nullptr;
#endif
	}
}

void VirtualMenuPanelRenderer::createTextures(SDL_Renderer &renderer)
{
	if (menuArt.surface != nullptr && menuArt.texture == nullptr) {
		menuArt.texture.reset(SDL_CreateTextureFromSurface(&renderer, menuArt.surface.get()));
#ifndef __ANDROID__
		menuArt.surface = nullptr;
#endif
	}
	if (menuArtLevelUp.surface != nullptr && menuArtLevelUp.texture == nullptr) {
		menuArtLevelUp.texture.reset(SDL_CreateTextureFromSurface(&renderer, menuArtLevelUp.surface.get()));
#ifndef __ANDROID__
		menuArtLevelUp.surface = nullptr;
#endif
	}
}

void VirtualDirectionPadRenderer::createTextures(SDL_Renderer &renderer)
{
	if (padArt.surface != nullptr && padArt.texture == nullptr) {
		padArt.texture.reset(SDL_CreateTextureFromSurface(&renderer, padArt.surface.get()));
#ifndef __ANDROID__
		padArt.surface = nullptr;
#endif
	}
	if (knobArt.surface != nullptr && knobArt.texture == nullptr) {
		knobArt.texture.reset(SDL_CreateTextureFromSurface(&renderer, knobArt.surface.get()));
#ifndef __ANDROID__
		knobArt.surface = nullptr;
#endif
	}
}

void VirtualGamepadRenderer::destroyTextures()
{
	menuPanelRenderer.destroyTextures();
	directionPadRenderer.destroyTextures();
	buttonArt.destroyTexture();
	potionArt.destroyTexture();
}

void VirtualMenuPanelRenderer::destroyTextures()
{
	menuArt.destroyTexture();
	menuArtLevelUp.destroyTexture();
}

void VirtualDirectionPadRenderer::destroyTextures()
{
	padArt.destroyTexture();
	knobArt.destroyTexture();
}

void InitVirtualGamepadTextures(SDL_Renderer &renderer)
{
	Renderer.createTextures(renderer);
}

void FreeVirtualGamepadTextures()
{
	Renderer.destroyTextures();
}

} // namespace devilution
