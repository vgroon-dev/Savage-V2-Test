#include "Images/amethyst_shard.h"
#include "Images/coal.h"
#include "Images/copper_ingot.h"
#include "Images/diamond.h"
#include "Images/dye_powder_blue.h"
#include "Images/emerald.h"
#include "Images/gold_ingot.h"
#include "Images/iron_ingot.h"
#include "Images/netherite_scrap.h"
#include "Images/redstone_dust.h"
#include "Images/quartz.h"
#include "Images/barrel_side.h"
#include "Images/obsidian.h"

#include "Images/horse.h"
#include "Images/villager.h"
#include "Images/iron_golem.h"
#include "Images/snow_golem.h"
#include "Images/donkey.h"
#include "Images/allay.h"
#include "Images/armadillo.h"
#include "Images/axolotl.h"
#include "Images/bat.h"
#include "Images/bee.h"
#include "Images/camel.h"
#include "Images/cat.h"
#include "Images/chicken.h"
#include "Images/cod.h"
#include "Images/copper_golem.h"
#include "Images/cow.h"
#include "Images/dolphin.h"
#include "Images/fox.h"
#include "Images/frog.h"
#include "Images/glow_squid.h"
#include "Images/goat.h"
#include "Images/happy_ghast.h"
#include "Images/llama.h"
#include "Images/ocelot.h"
#include "Images/panda.h"
#include "Images/parrot.h"
#include "Images/pig.h"
#include "Images/piglin.h"
#include "Images/pufferfish.h"
#include "Images/rabbit.h"
#include "Images/salmon.h"
#include "Images/sheep.h"
#include "Images/sniffer.h"
#include "Images/squid.h"
#include "Images/strider.h"
#include "Images/tadpole.h"
#include "Images/tropical_fish.h"
#include "Images/turtle.h"
#include "Images/wandering_trader.h"
#include "Images/wolf.h"
#include "Images/zombie_piglin.h"
#include "Images/zombie_villager.h"

void TickFunctions() {
	if (auraType < 2) {
		if (maxKillTick > currentKillTick && !canKillAuraDamage) {
	        currentKillTick = currentKillTick + 1;
		} else {
		    canKillAuraDamage = true;
			currentKillTick = 1;
		}
		if (maxMobAuraTick > currentMobTick && !canMobAuraDamage) {
	        currentMobTick = currentMobTick + 1;
		} else {
		    canMobAuraDamage = true;
			currentMobTick = 1;
		}
	}
	if (emulateNativeAttack) {
		rotations = true;
		targetLock = true;
	}
	if (autoClicker) {
		if (maxAutoClickTick > currentAutoClickTick && !canClick) {
	        currentAutoClickTick = currentAutoClickTick + 1;
		} else {
		    canClick = true;
			currentAutoClickTick = 1;
		}
	}
}

// Separador entre bloques dentro de una pagina.
static void PageSeparator() {
	ImGui::Dummy(ImVec2(0.0f, 4.0f * scaleGlobal));
	ImGui::Separator();
	ImGui::Dummy(ImVec2(0.0f, 2.0f * scaleGlobal));
}

struct IconToggle {
	const char* id;
	bool* value;
	GLint* icon;
};

// Iconos de las listas de mobs y de menas (paginas Combate y Visuales).
static GLint amethyst_shard_icon = 0;
static GLint coal_icon = 0;
static GLint copper_ingot_icon = 0;
static GLint diamond_icon = 0;
static GLint dye_powder_blue_icon = 0;
static GLint emerald_icon = 0;
static GLint gold_ingot_icon = 0;
static GLint iron_ingot_icon = 0;
static GLint netherite_scrap_icon = 0;
static GLint redstone_dust_icon = 0;
static GLint quartz_icon = 0;
static GLint barrel_side_icon = 0;
static GLint obsidian_icon = 0;
static GLint horse_icon = 0;
static GLint villager_icon = 0;
static GLint iron_golem_icon = 0;
static GLint snow_golem_icon = 0;
static GLint donkey_icon = 0;
static GLint allay_icon = 0;
static GLint armadillo_icon = 0;
static GLint axolotl_icon = 0;
static GLint bat_icon = 0;
static GLint bee_icon = 0;
static GLint camel_icon = 0;
static GLint cat_icon = 0;
static GLint chicken_icon = 0;
static GLint cod_icon = 0;
static GLint copper_golem_icon = 0;
static GLint cow_icon = 0;
static GLint dolphin_icon = 0;
static GLint fox_icon = 0;
static GLint frog_icon = 0;
static GLint glow_squid_icon = 0;
static GLint goat_icon = 0;
static GLint happy_ghast_icon = 0;
static GLint llama_icon = 0;
static GLint ocelot_icon = 0;
static GLint panda_icon = 0;
static GLint parrot_icon = 0;
static GLint pig_icon = 0;
static GLint piglin_icon = 0;
static GLint pufferfish_icon = 0;
static GLint rabbit_icon = 0;
static GLint salmon_icon = 0;
static GLint sheep_icon = 0;
static GLint sniffer_icon = 0;
static GLint squid_icon = 0;
static GLint strider_icon = 0;
static GLint tadpole_icon = 0;
static GLint tropical_fish_icon = 0;
static GLint turtle_icon = 0;
static GLint wandering_trader_icon = 0;
static GLint wolf_icon = 0;
static GLint zombie_piglin_icon = 0;
static GLint zombie_villager_icon = 0;

static void LoadMenuIcons() {
	if (!amethyst_shard_icon) amethyst_shard_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(AmethystShardIcon), sizeof(AmethystShardIcon));
	if (!coal_icon) coal_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CoalIcon), sizeof(CoalIcon));
	if (!copper_ingot_icon) copper_ingot_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CopperIngotIcon), sizeof(CopperIngotIcon));
	if (!diamond_icon) diamond_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(DiamondIcon), sizeof(DiamondIcon));
	if (!dye_powder_blue_icon) dye_powder_blue_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(DyePowderBlueIcon), sizeof(DyePowderBlueIcon));
	if (!emerald_icon) emerald_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(EmeraldIcon), sizeof(EmeraldIcon));
	if (!gold_ingot_icon) gold_ingot_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(GoldIngotIcon), sizeof(GoldIngotIcon));
	if (!iron_ingot_icon) iron_ingot_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(IronIngotIcon), sizeof(IronIngotIcon));
	if (!netherite_scrap_icon) netherite_scrap_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(NetheriteScrapIcon), sizeof(NetheriteScrapIcon));
	if (!redstone_dust_icon) redstone_dust_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(RedstoneDustIcon), sizeof(RedstoneDustIcon));
	if (!quartz_icon) quartz_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(QuartzIcon), sizeof(QuartzIcon));
	if (!barrel_side_icon) barrel_side_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(BarrelSideIcon), sizeof(BarrelSideIcon));
	if (!obsidian_icon) obsidian_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ObsidianIcon), sizeof(ObsidianIcon));
	if (!horse_icon) horse_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(HorseIcon), sizeof(HorseIcon));
	if (!villager_icon) villager_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(VillagerIcon), sizeof(VillagerIcon));
	if (!iron_golem_icon) iron_golem_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(IronGolemIcon), sizeof(IronGolemIcon));
	if (!snow_golem_icon) snow_golem_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(SnowGolemIcon), sizeof(SnowGolemIcon));
	if (!donkey_icon) donkey_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(DonkeyIcon), sizeof(DonkeyIcon));
	if (!allay_icon) allay_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(AllayIcon), sizeof(AllayIcon));
	if (!armadillo_icon) armadillo_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ArmadilloIcon), sizeof(ArmadilloIcon));
	if (!axolotl_icon) axolotl_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(AxolotlIcon), sizeof(AxolotlIcon));
	if (!bat_icon) bat_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(BatIcon), sizeof(BatIcon));
	if (!bee_icon) bee_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(BeeIcon), sizeof(BeeIcon));
	if (!camel_icon) camel_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CamelIcon), sizeof(CamelIcon));
	if (!cat_icon) cat_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CatIcon), sizeof(CatIcon));
	if (!chicken_icon) chicken_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ChickenIcon), sizeof(ChickenIcon));
	if (!cod_icon) cod_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CodIcon), sizeof(CodIcon));
	if (!copper_golem_icon) copper_golem_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CopperGolemIcon), sizeof(CopperGolemIcon));
	if (!cow_icon) cow_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(CowIcon), sizeof(CowIcon));
	if (!dolphin_icon) dolphin_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(DolphinIcon), sizeof(DolphinIcon));
	if (!fox_icon) fox_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(FoxIcon), sizeof(FoxIcon));
	if (!frog_icon) frog_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(FrogIcon), sizeof(FrogIcon));
	if (!glow_squid_icon) glow_squid_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(GlowSquidIcon), sizeof(GlowSquidIcon));
	if (!goat_icon) goat_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(GoatIcon), sizeof(GoatIcon));
	if (!happy_ghast_icon) happy_ghast_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(HappyGhastIcon), sizeof(HappyGhastIcon));
	if (!llama_icon) llama_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(LlamaIcon), sizeof(LlamaIcon));
	if (!ocelot_icon) ocelot_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(OcelotIcon), sizeof(OcelotIcon));
	if (!panda_icon) panda_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(PandaIcon), sizeof(PandaIcon));
	if (!parrot_icon) parrot_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ParrotIcon), sizeof(ParrotIcon));
	if (!pig_icon) pig_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(PigIcon), sizeof(PigIcon));
	if (!piglin_icon) piglin_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(PiglinIcon), sizeof(PiglinIcon));
	if (!pufferfish_icon) pufferfish_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(PufferfishIcon), sizeof(PufferfishIcon));
	if (!rabbit_icon) rabbit_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(RabbitIcon), sizeof(RabbitIcon));
	if (!salmon_icon) salmon_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(SalmonIcon), sizeof(SalmonIcon));
	if (!sheep_icon) sheep_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(SheepIcon), sizeof(SheepIcon));
	if (!sniffer_icon) sniffer_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(SnifferIcon), sizeof(SnifferIcon));
	if (!squid_icon) squid_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(SquidIcon), sizeof(SquidIcon));
	if (!strider_icon) strider_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(StriderIcon), sizeof(StriderIcon));
	if (!tadpole_icon) tadpole_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(TadpoleIcon), sizeof(TadpoleIcon));
	if (!tropical_fish_icon) tropical_fish_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(TropicalfishIcon), sizeof(TropicalfishIcon));
	if (!turtle_icon) turtle_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(TurtleIcon), sizeof(TurtleIcon));
	if (!wandering_trader_icon) wandering_trader_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(WanderingtraderIcon), sizeof(WanderingtraderIcon));
	if (!wolf_icon) wolf_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(WolfIcon), sizeof(WolfIcon));
	if (!zombie_piglin_icon) zombie_piglin_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ZombiepiglinIcon), sizeof(ZombiepiglinIcon));
	if (!zombie_villager_icon) zombie_villager_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(ZombievillagerIcon), sizeof(ZombievillagerIcon));
}

// Contenido de una pagina del panel. Lo usan el modo Panel y la vista
// clasica del modo Tarjetas (cardgui_gatyo.h).
void DrawPanelPage(int page) {
	const float calcResX = UiUnit();
	const float imageSize = ImGui::GetFontSize();
	GatyoPalette palette = GatyoGetPalette();
        switch (page) {
			case PAGE_MOVEMENT:
				ImGui::PushItemWidth(calcResX * 200);
				if (ImGui::BeginTabBar("Movements")) {
					if (!isLANGame) {
					if (ImGui::BeginTabItem(TL(S_TabSpeed))) {
						ImGui::DragInt(TL(S_WalkSpeed), &speedValue, 0.05f, 1, 50);
						Tip(S_TipSpeed);
                        ImGui::DragInt(TL(S_WaterSpeed), &waterSpeedValue, 0.05f, 1, 50);
						Tip(S_TipSpeed);
						ImGui::DragInt(TL(S_LavaSpeed), &lavaSpeedValue, 0.05f, 1, 50);
						Tip(S_TipSpeed);
						ModToggle(MOD_alwaysSprinting);
			            ImGui::SameLine();
                        ModToggle(MOD_noSlowDown);
						ModToggle(MOD_offSlowdownTrigger);
						ImGui::SameLine();
						ModToggle(MOD_noJumpDelay);
						PageSeparator();
						ModToggle(MOD_timer);
						if (timer) DrawTimerSettings(calcResX * 300, false);
						PageSeparator();
						MsModuleBlock(MOD_mvSpeed, calcResX * 300);
						ImGui::EndTabItem();
                    }
					}
					if (ImGui::BeginTabItem(TL(S_TabOther))) {
						if (!isLANGame) {
						ImGui::DragFloat(TL(S_JumpBoost), &jumpValue, 0.05f, 1, 50, "%.0f");
						ImGui::PushItemWidth(calcResX * 300);
				        ImGui::SliderFloat(TL(S_Gravity), &gravityValue, -0.08, 0.08, "%.2f");
						Tip(S_TipGravity);
                        ImGui::PopItemWidth();
						ModToggle(MOD_fastFall);
				        ModToggle(MOD_ladderFly);
				        ImGui::SameLine();
				        ModToggle(MOD_noclip);
				        ModToggle(MOD_creativeFly);
				        ImGui::SameLine();
				        ModToggle(MOD_forceCreativeFly);
						ModToggle(MOD_offWaterTrigger);
						ImGui::SameLine();
						ModToggle(MOD_strafe);
						PageSeparator();
						MsModuleBlock(MOD_step, calcResX * 300);
						MsModuleBlock(MOD_mvReverseStep, calcResX * 300);
						ModToggle(MOD_mvPhase);
						MsModuleBlock(MOD_mvClip, calcResX * 300);
						PageSeparator();
						}
						SectionTitle(S_AntiCheatSafe);
						ModToggle(MOD_offDrown);
						ImGui::SameLine();
			        	ModToggle(MOD_damageFly);
						ImGui::EndTabItem();
                    }
					if (!isLANGame && ImGui::BeginTabItem(TL(S_TabFly))) {
						DrawFlyTab();
						ImGui::EndTabItem();
					}
					ImGui::EndTabBar();
                }
				ImGui::PopItemWidth();
				break;
			case PAGE_COMBAT:
				if (BeginSlideTabBar("Tab1")) {
					static const StrId auraTypes[] = {S_AuraSingle, S_AuraNearest, S_AuraMulti};
					if (ImGui::BeginTabItem(TL(S_TabTargets))) {
						ImGui::PushID(21);
				        ModToggle(MOD_killAura);
				        if (killAura) {
                            ImGui::PushItemWidth(calcResX * 200);
                            if (ImGui::DragFloat(TL(S_AttackRange), &killRange, 0.015f, 1.0f, 10.0f, "%.1f")) {
					            if (killRange > rotationsRange) rotationsRange = killRange;
					        }
					        if (rotations || targetLock) {
						        if(ImGui::DragFloat(TL(S_LockRange), &rotationsRange, 0.015f, 1.0f, 100.0f, "%.1f")) {
							        if (killRange > rotationsRange) killRange = rotationsRange;
						        }
					        }
							if (!useGeyserCooldown) {
					            ImGui::DragInt(TL(S_HitDelay), &maxKillTick, 0.05f, 1, 150);
								Tip(S_TipDelayTicks);
							    ImGui::SameLine();
							}
							ModToggle(MOD_useGeyserCooldown);
							ImGui::PopItemWidth();
							DrawKillAuraSwitchSettings(calcResX * 300);
				        }
						MsModuleBlock(MOD_hitBox, calcResX * 300);
				        PageSeparator();
				        SectionTitle(S_AuraSettings);
				        ImGui::PushItemWidth(calcResX * 300);
						if (!useGeyserCooldown && !emulateNativeAttack) {
							ComboT(TL(S_AuraType), &auraType, auraTypes, 3);
						} else {
							if (auraType == 2) auraType = 1;
							ComboT(TL(S_AuraType), &auraType, auraTypes, 2);
						}
						Tip(S_TipAuraType);
                        ImGui::PopItemWidth();
			            ModToggle(MOD_swing);
			            ImGui::SameLine();
						if (!emulateNativeAttack) {
							ModToggle(MOD_rotations);
				            ModToggle(MOD_targetLock);
							ImGui::SameLine();
						}
						ModToggle(MOD_hurtCheck);
						ModToggle(MOD_emulateNativeAttack);
				        ImGui::PopID();
				        ImGui::EndTabItem();
                    }
					if (ImGui::BeginTabItem(TL(S_TabMobs))) {
						if (ImGui::BeginTabBar("TabMobs")) {
							ImGui::PushID(22);
					    	if (ImGui::BeginTabItem(TL(S_TabMain))) {
				                ModToggle(MOD_mobAura);
				                if (mobAura) {
					                ImGui::PushItemWidth(calcResX * 200);
                                    ImGui::DragFloat(TL(S_MobRange), &mobAuraRange, 0.015f, 1.0f, 10.0f, "%.1f");
						    	    if (!useGeyserCooldown) {
								        ImGui::DragInt(TL(S_MobDelay), &maxMobAuraTick, 0.05f, 1, 150);
										Tip(S_TipDelayTicks);
								        ImGui::SameLine();
							        }
							        ModToggle(MOD_useGeyserCooldown);
                                    ImGui::PopItemWidth();
				                }

				                PageSeparator();

				                SectionTitle(S_AuraSettings);
				                ImGui::PushItemWidth(calcResX * 300);
                                if (!useGeyserCooldown) {
							        ComboT(TL(S_AuraType), &auraType, auraTypes, 3);
						        } else {
							        if (auraType == 2) auraType = 1;
							        ComboT(TL(S_AuraType), &auraType, auraTypes, 2);
						        }
								Tip(S_TipAuraType);
								ImGui::PopItemWidth();
			                    ModToggle(MOD_swing);
			                    ImGui::SameLine();
			                    ModToggle(MOD_rotations);
				                ModToggle(MOD_targetLock);
						        ImGui::SameLine();
						        ModToggle(MOD_hurtCheck);
						        ImGui::EndTabItem();
                             }
						     if (ImGui::BeginTabItem(TL(S_TabMobList))) {
								MutedText(T(S_MobListHint));
						        ImGui::BeginChild("MobAuraPanel", ImVec2(0, 0), true);
								static const IconToggle mobs[] = {
									{"##Horses", &noHorses, &horse_icon}, {"##Villagers", &noVillagers, &villager_icon},
									{"##Snowmans", &noSnowMan, &snow_golem_icon}, {"##Iron Golems", &noIronGolem, &iron_golem_icon},
									{"##Donkeys", &noDonkeys, &donkey_icon}, {"##Allays", &noAllays, &allay_icon},
									{"##Armadillos", &noArmadillos, &armadillo_icon}, {"##Axolotls", &noAxolotls, &axolotl_icon},
									{"##Bats", &noBats, &bat_icon}, {"##Bees", &noBees, &bee_icon},
									{"##Camels", &noCamels, &camel_icon}, {"##Cats", &noCats, &cat_icon},
									{"##Chickens", &noChickens, &chicken_icon}, {"##Cods", &noCods, &cod_icon},
									{"##Copper Golems", &noCopperGolems, &copper_golem_icon}, {"##Cows", &noCows, &cow_icon},
									{"##Dolphins", &noDolphins, &dolphin_icon}, {"##Foxes", &noFoxes, &fox_icon},
									{"##Frogs", &noFrogs, &frog_icon}, {"##Glow Squids", &noGlowSquids, &glow_squid_icon},
									{"##Goats", &noGoats, &goat_icon}, {"##Happy Ghasts", &noHappyGhasts, &happy_ghast_icon},
									{"##Llamas", &noLlamas, &llama_icon}, {"##Ocelots", &noOcelots, &ocelot_icon},
									{"##Pandas", &noPandas, &panda_icon}, {"##Parrots", &noParrots, &parrot_icon},
									{"##Pigs", &noPigs, &pig_icon}, {"##Piglins", &noPiglins, &piglin_icon},
									{"##Pufferfishes", &noPufferfishes, &pufferfish_icon}, {"##Rabbits", &noRabbits, &rabbit_icon},
									{"##Salmons", &noSalmons, &salmon_icon}, {"##Sheeps", &noSheeps, &sheep_icon},
									{"##Sniffers", &noSniffers, &sniffer_icon}, {"##Squids", &noSquids, &squid_icon},
									{"##Striders", &noStriders, &strider_icon}, {"##Tadpoles", &noTadpoles, &tadpole_icon},
									{"##Tropical fishes", &noTropicalfishes, &tropical_fish_icon}, {"##Turtles", &noTurtles, &turtle_icon},
									{"##Wandering traders", &noWanderingtraders, &wandering_trader_icon}, {"##Wolfs", &noWolfs, &wolf_icon},
									{"##Zombie piglins", &noZombiepiglins, &zombie_piglin_icon}, {"##Zombie villagers", &noZombievillagers, &zombie_villager_icon},
								};
								ImGui::SetWindowFontScale(1.75);
								for (int i = 0; i < IM_ARRAYSIZE(mobs); i++) {
									if (i % 4 != 0) ImGui::SameLine();
									ImGui::Checkbox(mobs[i].id, mobs[i].value);
									ImGui::SameLine();
									ImGui::Image((ImTextureID)(intptr_t)*mobs[i].icon, ImVec2(imageSize * 2.25, imageSize * 2.25));
								}
								ImGui::SetWindowFontScale(1.0);
						        ImGui::EndChild();
							    ImGui::EndTabItem();
                            }
							ImGui::PopID();
							ImGui::EndTabBar();
                        }
						ImGui::EndTabItem();
                    }
					if (ImGui::BeginTabItem(TL(S_TabOther))) {
						ModToggle(MOD_killItems);
				        ImGui::SameLine();
				        ModToggle(MOD_antiFireball);
						ImGui::PushItemWidth(calcResX * 200);
						ModToggle(MOD_autoClicker);
						if (autoClicker) {
							ImGui::SameLine();
						    ImGui::DragInt(TL(S_ClickDelay), &maxAutoClickTick, 0.05f, 1, 150);
							Tip(S_TipDelayTicks);
						}
						if (!isLANGame) {
							MsModuleBlock(MOD_antiKnockback, calcResX * 300);
						}
						ImGui::PopItemWidth();
						PageSeparator();
						ModToggle(MOD_offhand);
						if (offhand) DrawOffhandSettings(calcResX * 300);
						PageSeparator();
						ModToggle(MOD_autoHotbar);
						if (autoHotbar) DrawAutoHotbarSettings(calcResX * 300);
						PageSeparator();
						ModToggle(MOD_crystalPlacer);
						MsModuleBlock(MOD_crystalHelper, calcResX * 300);
						ModToggle(MOD_antiCrystal);
						if (antiCrystal) MsDraw(MOD_antiCrystal, calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_selfTrap, calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_surround, calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_autoHoleFill, calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_autoAnvil, calcResX * 300);
						MsModuleBlock(MOD_autoSand, calcResX * 300);
						MsModuleBlock(MOD_autoArmor, calcResX * 300);
						PageSeparator();
						ModToggle(MOD_autoTrap);
						if (autoTrap) DrawAutoTrapSettings(calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_counterRotation, calcResX * 300);
						PageSeparator();
						ModToggle(MOD_criticals);
						MsModuleBlock(MOD_fastUse, calcResX * 300);
						MsModuleBlock(MOD_autoBowRelease, calcResX * 300);
						MsModuleBlock(MOD_switcher, calcResX * 300);
						MsModuleBlock(MOD_eatFix, calcResX * 300);
						ImGui::EndTabItem();
                    }
					if (ImGui::BeginTabItem(TL(S_TabGatoAuraX))) {
						DrawGatoAuraXTab();
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabPlus999))) {
						DrawPlus999AuraTab();
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabAutoCrystal))) {
						DrawAutoCrystalTab();
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabAutoCrystalX))) {
						DrawAutoCrystalXTab();
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabBlast))) {
						DrawBlastTab();
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabCpvp))) {
						MsModuleBlock(MOD_kaPlus, calcResX * 300);
						PageSeparator();
						MsModuleBlock(MOD_crystalAura, calcResX * 300);
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabPopCounter))) {
						ModToggle(MOD_popCounter);
						if (popCounter) DrawPopCounterSettings(calcResX * 300, false);
						ImGui::EndTabItem();
					}
					EndSlideTabBar();
                }
				break;
			case PAGE_BUILDING:
				ModToggle(MOD_autoMapart);
				DrawAutoMapartSettings(calcResX * 300);  // tarjeta compacta: el Studio se abre desde aqui aunque el modulo este apagado
				PageSeparator();
				ModToggle(MOD_clickAutoMine);
                ImGui::SameLine();
                ModToggle(MOD_fastBridge);
                MsModuleBlock(MOD_blockReach, calcResX * 300);
				PageSeparator();
				ModToggle(MOD_platform);
				if (platform) DrawPlatformSettings(calcResX * 300);
				PageSeparator();
				ModToggle(MOD_packetMine);
				if (packetMine) DrawPacketMineSettings(calcResX * 300);
				PageSeparator();
				MsModuleBlock(MOD_autoObsidian, calcResX * 300);
				PageSeparator();
				MsModuleBlock(MOD_basePlace, calcResX * 300);
				break;
			case PAGE_PLAYERS:
				ModToggle(MOD_antiBot);
				if (ImGui::BeginTabBar("Tab3")) {
					if (ImGui::BeginTabItem(TL(S_TabAll))) {
						ImGui::BeginChild("PlayersPanel", ImVec2(0, 0), true);
						std::vector<PlayerStruct> sortedPlayers = g_world.players;
						if (!sortedPlayers.empty()) insertionSortPlayers(sortedPlayers);
						bool anyPlayer = false;
			            for (PlayerStruct player : sortedPlayers) {
							if (!player.isBot) {
								anyPlayer = true;
								ImVec4 nameColor = palette.text;
								if (player.isProtected) nameColor = GatyoState::Danger;
								else if (player.isFriend) nameColor = GatyoState::Friend;
								ImGui::PushID(player.nickname.c_str());
								ImGuiColoredText(player.nameTag, nameColor);
								if (!player.isFriend) {
                                    ImGui::SameLine();
								    if (ImGui::Button(TL(S_AddFriend))) {
                                        friendList.push_back(player.nickname);
                                    }
						            ImGui::SameLine();
						            if (ImGui::Button(TL(S_AddBot))) {
                                        botList.push_back(player.nickname);
                                    }
								}
								ImGui::Separator();
				                ImGui::PopID();
							}
                        }
						if (!anyPlayer) MutedText(T(S_HudNoPlayers));
						ImGui::EndChild();
				        ImGui::EndTabItem();
				    }
					if (ImGui::BeginTabItem(TL(S_TabFriends))) {
						ImGui::BeginChild("FriendsPanel", ImVec2(0, 0), true);
						if (friendList.empty()) MutedText(T(S_EmptyList));
			            for (std::string player : friendList) {
							ImGui::PushID(player.c_str());
							ImGuiColoredText(player, GatyoState::Friend);
                            ImGui::SameLine();
						    if (ImGui::Button(TL(S_RemoveFriend))) {
                                friendList.erase(std::remove(friendList.begin(), friendList.end(), player), friendList.end());
                            }
						    ImGui::Separator();
				            ImGui::PopID();
                        }
						ImGui::EndChild();
				        ImGui::EndTabItem();
				    }
					if (ImGui::BeginTabItem(TL(S_TabBots))) {
						ImGui::BeginChild("BotsPanel", ImVec2(0, 0), true);
						if (botList.empty()) MutedText(T(S_EmptyList));
			            for (std::string bot : botList) {
							ImGui::PushID(bot.c_str());
							ImGuiColoredText(bot, GatyoState::Bot);
                            ImGui::SameLine();
						    if (ImGui::Button(TL(S_RemoveBot))) {
                                botList.erase(std::remove(botList.begin(), botList.end(), bot), botList.end());
                            }
						    ImGui::Separator();
				            ImGui::PopID();
                        }
						ImGui::EndChild();
				        ImGui::EndTabItem();
				    }
					if (ImGui::BeginTabItem(TL(S_TabFakePlayer))) {
						DrawFakePlayerSettings(calcResX * 300, false);
						ImGui::EndTabItem();
					}
				    ImGui::EndTabBar();
				}
				break;
			case PAGE_VISUALS:
				if (ImGui::BeginTabBar("Tab4")) {
					if (ImGui::BeginTabItem(TL(S_TabXray))) {
						ModToggle(MOD_xrayCaves);
						ImGui::SameLine();
						ModToggle(MOD_xrayCam);
						ImGui::BeginChild("XrayPanel", ImVec2(0, 0), xrayDefault);
						ModToggle(MOD_xrayDefault);
						if (xrayDefault) {
							ImGui::Separator();
							static const IconToggle ores[] = {
								{"##Diamond", &xrayDiamond, &diamond_icon}, {"##Iron", &xrayIron, &iron_ingot_icon},
								{"##Gold", &xrayGold, &gold_ingot_icon}, {"##Coal", &xrayCoal, &coal_icon},
								{"##Copper", &xrayCopper, &copper_ingot_icon}, {"##Lapis", &xrayLapis, &dye_powder_blue_icon},
								{"##Emerald", &xrayEmerald, &emerald_icon}, {"##Redstone", &xrayRedstone, &redstone_dust_icon},
								{"##Amethyst", &xrayAmethyst, &amethyst_shard_icon}, {"##Netherite", &xrayNetherite, &netherite_scrap_icon},
								{"##Quartz", &xrayQuartz, &quartz_icon}, {"##Obsidian", &xrayObsidian, &obsidian_icon},
								{"##Barrel", &xrayBarrel, &barrel_side_icon},
							};
							float columnWidth = calcResX * 170;
							for (int i = 0; i < IM_ARRAYSIZE(ores); i++) {
								if (i % 3 != 0) ImGui::SameLine(ImGui::GetStyle().WindowPadding.x + columnWidth * (i % 3));
								if (ImGui::Checkbox(ores[i].id, ores[i].value)) {
									if (*ores[i].value) rebuildChunkGeometry = true;
								}
								ImGui::SameLine();
								ImGui::Image((ImTextureID)(intptr_t)*ores[i].icon, ImVec2(imageSize * 1.5, imageSize * 1.5));
							}
						}
						ImGui::EndChild();
						ImGui::EndTabItem();
				    }
					if (ImGui::BeginTabItem(TL(S_TabRender))) {
				        ImGui::PushItemWidth(calcResX * 300);
						static const StrId fogModes[] = {S_FogOff, S_FogClear, S_FogWeather, S_FogWater, S_FogLava, S_FogLavaFireRes, S_FogPowderSnow};
				        ComboT(TL(S_FogMode), &fogState, fogModes, IM_ARRAYSIZE(fogModes));
						ImGui::PopItemWidth();
						if (chamsint > 1) PageSeparator();
				        ImGui::PushItemWidth(calcResX * 450);
						static const StrId chamsModes[] = {S_ChamsOff, S_ChamsDefault, S_ChamsShading, S_ChamsWireframe, S_ChamsOutline, S_ChamsVisOutline, S_ChamsVisShading, S_ChamsVisBoth};
				        ComboT(TL(S_Chams), &chamsint, chamsModes, IM_ARRAYSIZE(chamsModes));
						ImGui::PopItemWidth();
				        if (chamsint > 1) {
                            ImGui::ColorEdit3(TL(S_VisibleColor), (float *) &visibleColor, ImGuiColorEditFlags_NoInputs);
                            ImGui::SameLine();
                            ImGui::Checkbox("RGB##visible", &enableRainbow);
							Tip(S_TipChamsRgb);
				        }
                        if (chamsint == 6 || chamsint == 7) {
                            ImGui::ColorEdit3(TL(S_WallColor), (float *) &inWallColor, ImGuiColorEditFlags_NoInputs);
                            ImGui::SameLine();
                            ImGui::Checkbox("RGB##wall", &enableRainbowWall);
							Tip(S_TipChamsRgb);
                        }
				        if (chamsint > 1) PageSeparator();
						PageSeparator();
						ModToggle(MOD_crystalChams);
						if (crystalChams) DrawCrystalChamsSettings(calcResX * 300);
						ModToggle(MOD_charms);
						if (charms) DrawCharmsSettings(calcResX * 300);
						ModToggle(MOD_nametags);
						if (nametags) DrawNametagsSettings(calcResX * 300);
						ModToggle(MOD_viewModel);
						if (viewModel) DrawViewModelSettings(calcResX * 450);
						ModToggle(MOD_swingSpeed);
						if (swingSpeed) DrawSwingSpeedSettings(calcResX * 300);
						ModToggle(MOD_shulkerPreview);
						if (shulkerPreview) DrawShulkerPreviewSettings(calcResX * 300);
						ModToggle(MOD_noRender);
						if (noRender) {
							ModToggle(MOD_noRenderEntities);
							ImGui::SameLine();
							ModToggle(MOD_noRenderBlockEntities);
							ModToggle(MOD_noRenderParticles);
							ImGui::SameLine();
							ModToggle(MOD_noRenderWeather);
						}
						ModToggle(MOD_enableFov);
                        if (enableFov) {
					        ImGui::SameLine();
                            ImGui::PushItemWidth(calcResX * 400);
                            ImGui::SliderFloat(TL(S_Fov), &fov, -90.0f, 90.0f, "%.0f");
                            ImGui::PopItemWidth();
                        }
						ModToggle(MOD_customFov);
						if (customFov) {
							ImGui::SameLine();
							ImGui::PushItemWidth(calcResX * 400);
							ImGui::SliderFloat(TL(S_CustomFovValue), &customFovValue, 1.0f, 359.0f, "%.0f");
							ImGui::PopItemWidth();
						}
						ModToggle(MOD_fullBright);
				        ImGui::SameLine();
			        	ModToggle(MOD_osmtBoost);
						ImGui::SameLine();
						ModToggle(MOD_look360);
                        ModToggle(MOD_noHurtCam);
			 	        ImGui::SameLine();
				        ModToggle(MOD_noCamDist);
				        ModToggle(MOD_noBoatRotation);
						ImGui::SameLine();
				        ModToggle(MOD_noCamSleep);
                        ModToggle(MOD_placeCam);
						ImGui::SameLine();
			            ModToggle(MOD_antiInvis);
						if (!isLANGame) {
			            ModToggle(MOD_derp);
				        ImGui::SameLine();
						}
						ModToggle(MOD_noBlur);
						ImGui::SameLine();
						ModToggle(MOD_antiBlind);
						if (antiBlind) {
							if (fogState == 0) fogState = 1;
						}
						ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabAmbience))) {
					MsModuleBlock(MOD_ambience, calcResX * 300);
					PageSeparator();
					MsModuleBlock(MOD_skybox, calcResX * 300);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabEffects))) {
					MsModuleBlock(MOD_shaders, calcResX * 300);
					if (shaders) {
						// diagnostico: todos los dibujos del proximo frame a logcat
						ImGui::BeginDisabled(!g_visuals.inWorld);
						if (ImGui::Button(uiLang == 1 ? "Diagnose one frame" : "Diagnóstico de un frame")) ShadersRequestDump();
						ImGui::EndDisabled();
					}
					PageSeparator();
					MsModuleBlock(MOD_glintColor, calcResX * 300);
					PageSeparator();
					MsModuleBlock(MOD_targetRing, calcResX * 300);
					PageSeparator();
					MsModuleBlock(MOD_groundRings, calcResX * 300);
					if (groundRings) {
						ImGui::BeginDisabled(!g_visuals.inWorld);
						if (ImGui::Button(TL(S_CharmsTest))) VfxPreviewRings();
						ImGui::EndDisabled();
					}
					PageSeparator();
					MsModuleBlock(MOD_offscreenArrows, calcResX * 300);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabEsp))) {
					ImGui::PushItemWidth(calcResX * 260);
					ModToggle(MOD_esp);
					if (esp) {
						SectionTitle(S_SectionElements);
						ModToggle(MOD_espBox);
						ImGui::SameLine();
						ModToggle(MOD_espLine);
						ImGui::SameLine();
						ModToggle(MOD_espDistance);
						ModToggle(MOD_espNametag);
						ImGui::SameLine();
						ModToggle(MOD_espHealth);
						ImGui::SameLine();
						ModToggle(MOD_espPlatform);
						ModToggle(MOD_espHealthBar);
						ImGui::SameLine();
						ModToggle(MOD_espHealthColor);
						ImGui::SameLine();
						ModToggle(MOD_espPops);

						SectionTitle(S_SectionBox);
						static const StrId boxStyles[] = {S_BoxFull, S_BoxCorners, S_BoxSoft};
						ComboT(TL(S_EspBoxStyle), &espBoxStyle, boxStyles, IM_ARRAYSIZE(boxStyles));
						ImGui::SliderFloat(TL(S_Thickness), &espThickness, 0.5f, 6.0f, "%.1f");
						ImGui::SameLine();
						ImGui::SliderFloat(TL(S_Opacity), &espOpacity, 0.1f, 1.0f, "%.2f");
						ModToggle(MOD_espDistanceScale);
						ImGui::SameLine();
						ModToggle(MOD_espHealthGradient);
						ModToggle(MOD_espPaletteColor);

						SectionTitle(S_SectionTracers);
						static const StrId origins[] = {S_OriginCrosshair, S_OriginBottom, S_OriginTop};
						ComboT(TL(S_TracerOrigin), &espLineMode, origins, IM_ARRAYSIZE(origins));
						ImGui::SameLine();
						ImGui::SliderFloat("##tracer_thickness", &tracerThickness, 0.5f, 6.0f, "%.1f");
						Tip(S_Thickness);
						ModToggle(MOD_tracerGradient);
					}
					SectionTitle(S_SectionDamage);
					ModToggle(MOD_damageIndicators);
					if (damageIndicators) {
						ImGui::SliderFloat(TL(S_DmgSize), &dmgSize, 0.5f, 2.5f, "%.2fx");
						ImGui::SameLine();
						ImGui::SliderFloat(TL(S_DmgDuration), &dmgDuration, 0.4f, 3.0f, "%.1f");
						static const StrId dmgModes[] = {S_DmgClassic, S_DmgPalette, S_DmgCustom};
						ComboT(TL(S_DmgColorMode), &dmgColorMode, dmgModes, IM_ARRAYSIZE(dmgModes));
						if (dmgColorMode == 2) {
							ImGui::SameLine();
							ImGui::ColorEdit3("##dmg_color", dmgColor, ImGuiColorEditFlags_NoInputs);
						}
					}
					ImGui::PopItemWidth();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabWorld))) {
					DrawVisualsWorldTab(calcResX);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabAllEsp))) {
					ModToggle(MOD_allEsp);
					if (allEsp) DrawAllEspSettings(calcResX * 300, false);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabInterface))) {
					ImGui::PushItemWidth(calcResX * 300);
					ImGui::SliderInt(TL(S_GameFontSize), &fontSize, 0, 10);
					ImGui::PopItemWidth();
					ModToggle(MOD_showPaperdoll);
					ImGui::SameLine();
					ModToggle(MOD_noCaveVignette);
					ModToggle(MOD_deathPosition);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabPalette))) {
					DrawPaletteTab();
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
				break;
			case PAGE_HUD:
				DrawHudPage();
				break;
			case PAGE_APPEARANCE:
				DrawAppearancePage();
				break;
			case PAGE_KEYBINDS: {
				ImGui::BeginChild("HotkeyPanel", ImVec2(0, 0), true);
				DrawScreenButtonsSettings(calcResX * 360);
				MutedText(T(S_TipKeybinds));
				ImGui::PushItemWidth(calcResX * 360);
				const char* hotkeyNames[64];
				for (int i = 0; i < kHotkeyCount; i++) hotkeyNames[i] = HotkeyName(i);
				SectionTitle(S_AndroidButtons);
                ImGui::Combo(TL(S_KeyVolumeUp), &hotkeyVolumeUp, hotkeyNames, kHotkeyCount);
				ImGui::Combo(TL(S_KeyVolumeDown), &hotkeyVolumeDown, hotkeyNames, kHotkeyCount);
				ImGui::Combo(TL(S_KeyBack), &hotkeyBack, hotkeyNames, kHotkeyCount);
				SectionTitle(S_KeyboardButtons);
				int* letters[26] = {
					&hotkey_A, &hotkey_B, &hotkey_C, &hotkey_D, &hotkey_E, &hotkey_F, &hotkey_G, &hotkey_H, &hotkey_I,
					&hotkey_J, &hotkey_K, &hotkey_L, &hotkey_M, &hotkey_N, &hotkey_O, &hotkey_P, &hotkey_Q, &hotkey_R,
					&hotkey_S, &hotkey_T, &hotkey_U, &hotkey_V, &hotkey_W, &hotkey_X, &hotkey_Y, &hotkey_Z,
				};
				for (int i = 0; i < 26; i++) {
					char label[64];
					snprintf(label, sizeof(label), T(S_KeyLetter), 'A' + i);
					snprintf(label + strlen(label), sizeof(label) - strlen(label), "###key_%c", 'A' + i);
					ImGui::Combo(label, letters[i], hotkeyNames, kHotkeyCount);
				}
				int* numpad[10] = {
					&hotkey_numpad_0, &hotkey_numpad_1, &hotkey_numpad_2, &hotkey_numpad_3, &hotkey_numpad_4,
					&hotkey_numpad_5, &hotkey_numpad_6, &hotkey_numpad_7, &hotkey_numpad_8, &hotkey_numpad_9,
				};
				for (int i = 0; i < 10; i++) {
					char label[64];
					snprintf(label, sizeof(label), T(S_KeyNumpad), i);
					snprintf(label + strlen(label), sizeof(label) - strlen(label), "###numpad_%d", i);
					ImGui::Combo(label, numpad[i], hotkeyNames, kHotkeyCount);
				}
                ImGui::PopItemWidth();
				TouchScroll();
				ImGui::EndChild();
				break;
			}
			case PAGE_OTHER:
				if (ImGui::BeginTabBar("Tab2")) {
					if (ImGui::BeginTabItem("Iris")) {
						ModToggle(MOD_iris);
						DrawIrisSettings(calcResX * 300);
						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem(TL(S_TabTweaks))) {
				        ModToggle(MOD_unlockMarket);
                        ModToggle(MOD_fastDrop);
						ImGui::SameLine();
						ModToggle(MOD_noEmoteCooldown);
						ImGui::EndTabItem();
			    }
				if (ImGui::BeginTabItem(TL(S_TabLan))) {
				    ImGui::PushItemWidth(calcResX * 300);
				    ImGui::DragInt(TL(S_HostMaxPlayers), &myMaxPlayers, 0.05f, 1, 1000);
					Tip(S_TipHostMax);
					ImGui::PopItemWidth();
				    ImGui::EndTabItem();
                }
				if (ImGui::BeginTabItem(TL(S_TabChat))) {
					ModToggle(MOD_chatModule);
					if (chatModule) DrawChatSettings(calcResX * 300, false);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabQuickCommands))) {
					DrawQuickCommandsSettings(calcResX * 300);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(TL(S_TabWelcomer))) {
					ModToggle(MOD_welcomer);
					if (welcomer) DrawWelcomerSettings(calcResX * 300, false);
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
                }
				break;
			case PAGE_CONFIG:
				DrawConfigPage();
				break;
            case PAGE_INFO:
				DrawInfoPage();
                break;
        }
}

void BeginDraw() {
    if (!panic) {
     ImGuiIO &io = ImGui::GetIO();
     ImVec2 center = ImGui::GetMainViewport()->GetCenter();
     // Los anchos de abajo estan en unidades de la resolucion de referencia;
     // esta sombra local les suma la escala del menu.
     const float calcResX = UiUnit();

     GatyoLiquid::guiPainter=DrawMenuBackgroundSource;
     GatyoLiquid::guiHasSources=uiBgImage || uiBgVideo || uiBgStyle!=BG_NONE;
     GatyoApplyTheme();
     ProcessTextInput();
     ProcessFileResults();
     ProcessVideoNotices();
     BeginTouchFrame();

     if (CI) {
         LevelRenderer* topRender = CI->getLevelRenderer();
         if (topRender) {
             LevelRendererCamera* topPlayer = topRender->getLevelRendererPlayer();
             if (topPlayer) {
                 CameraPos = topPlayer->getCameraPos();
                 // vista del frame para lo que se dibuja sobre el mundo desde el HUD (TargetHUD)
                 g_view = {glm::vec3(CameraPos.x, CameraPos.y, CameraPos.z), topPlayer->getFov(), glm::vec2(screenWidth, screenHeight), CI->getViewMatrix()};
                 g_viewValid = !inMenu;
             }
         }
     }

     // copia de lo que publico el hilo del juego; todo lo de abajo dibuja desde ahi
     VisualsCopyFrame();
     if (screenTint && CI && !inMenu && inHudScreen) RenderScreenTint(ImGui::GetBackgroundDrawList());
     RenderHud(ImGui::GetBackgroundDrawList(), g_hudEditor);
     AmDrawMiniHud(ImGui::GetBackgroundDrawList());

	 LoadMenuIcons();


	 AmUiTick();
	 if (g_hudEditor) {
		 DrawHudEditor();
	 } else if (!readMe) {
		 DrawIntroWindow(center);
	 } else if (AmRegistering()) {
		 DrawAmRegisterBanner();
	 } else if (g_amStudio) {
		 DrawAutoMapartStudio();
	 } else if (uiLayout == 1) {
		 DrawClickGui();
	 } else if (uiLayout == 2) {
		 DrawCardGui();
	 } else {
		static double shownTime = -1.0;
		if (shownTime < 0.0) shownTime = ImGui::GetTime();

		ImVec2 windowSize(ImMin(screenWidth / 2.2f * uiScale, screenWidth * 0.96f), ImMin(screenHeight / 1.3f * uiScale, screenHeight * 0.94f));
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
		char title[96];
		snprintf(title, sizeof(title), "Savage | Minecraft 1.21.111 (%s)###GatyoMain", kArchName);

		// plegar/desplegar animado (panelanim_gatyo.h): el toque en la barra
		// empieza el cierre y el panel se pliega al terminar
		PanelAnimPanelPreBegin(title);
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, PanelAnimPanelAlpha(GatyoTransition(shownTime, 0.35f)));
		bool panelOpen = ImGui::Begin(title, NULL, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
		PanelAnimPanelPostBegin();
		{
			// tocar cualquier parte de la barra de titulo pliega o despliega el
			// panel, no solo la flecha; arrastrarla lo sigue moviendo
			ImGuiContext& g = *GImGui;
			ImGuiWindow* panel = ImGui::GetCurrentWindow();
			ImRect bar = panel->TitleBarRect();
			float slop = 14.0f * scaleGlobal;
			bool tapped = ImGui::IsMouseReleased(ImGuiMouseButton_Left) && g.ActiveIdPreviousFrame == panel->MoveId &&
			              bar.Contains(g.IO.MouseClickedPos[ImGuiMouseButton_Left]) && g.IO.MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] < slop * slop;
			if (tapped && g.IO.MouseClickedLastCount[ImGuiMouseButton_Left] < 2) panel->WantCollapseToggle = true;
		}
		if (panelOpen) {
		g_window = ImGui::GetCurrentWindow();
		GatyoPalette palette = GatyoGetPalette();

		DrawMenuBackground();

		// filo con el degradado de marca bajo la barra de titulo
		ImRect titleBar = g_window->TitleBarRect();
		ImDrawList* windowDraw = ImGui::GetWindowDrawList();
		int flowStart = windowDraw->VtxBuffer.Size;
		if (!uiLiquidGlass) windowDraw->AddRectFilled(ImVec2(titleBar.Min.x, titleBar.Max.y - 2.0f * scaleGlobal), titleBar.Max, GatyoU32(ImVec4(1, 1, 1, 1)));
		GatyoShadeVerts(windowDraw, flowStart, windowDraw->VtxBuffer.Size, false);

		DrawSidebar(calcResX * 235);

		ImGui::SameLine();
        ImVec2 startVertical = ImGui::GetCursorScreenPos();
        startVertical.y = titleBar.Max.y;
        ImVec2 endVertical = ImVec2(startVertical.x, ImGui::GetWindowPos().y + ImGui::GetWindowHeight());
        if (!uiLiquidGlass) windowDraw->AddLine(startVertical, endVertical, GatyoU32(GatyoAlpha(palette.border, 0.8f)), ImMax(1.0f, scaleGlobal * 1.5f));
        ImGui::SameLine(0, ImGui::GetStyle().ItemSpacing.x * 2.0f);

		if (pageId != g_lastPage) {
			g_lastPage = pageId;
			g_pageSwitchTime = ImGui::GetTime();
		}
		float pageFade = GatyoTransition(g_pageSwitchTime, 0.25f);
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * pageFade);
		ImGui::BeginChild("##gatyo_content", ImVec2(0, 0), false);

		if (SearchActive()) {
			DrawSearchResults();
		} else {
		DrawPageHeader(pageId);
		DrawFavoritesStrip();

        DrawPanelPage(pageId);
		}
		TouchScroll();
		ImGui::EndChild();
		ImGui::PopStyleVar();
		DrawConfirmModal();
		}
		ImGui::End();
		ImGui::PopStyleVar();
	 }
	}

	
	if (CI != NULL) {
		if (!inMenu && !panic) {
			if (inHudScreen) {
				glm::mat4 currentViewMatrix = CI->getViewMatrix();
                LevelRenderer *Render = CI->getLevelRenderer();
                if (Render) {
                    LevelRendererCamera *RenderPlayer = Render->getLevelRendererPlayer();
                    if (RenderPlayer) {
                        glm::vec2 currentFov = RenderPlayer->getFov();
                        CameraPos = RenderPlayer->getCameraPos();
                    
                        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
                        g_view = {glm::vec3(CameraPos.x, CameraPos.y, CameraPos.z), currentFov, glm::vec2(screenWidth, screenHeight), currentViewMatrix};
                        RenderVisualsWorld(draw_list);
                        RenderWorldEsp(draw_list);
                        UpdateDamageIndicators(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (xrayDefault) RenderOreESP(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (deathPosition) RenderDeathPosition(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (esp) RenderESP(draw_list, CameraPos, currentFov, currentViewMatrix);
                        RenderGatoAuraXTarget(draw_list, CameraPos, currentFov, currentViewMatrix);
                        RenderPlus999AuraTarget(draw_list);
                        RenderNametags(draw_list);
                        if (autoCrystal) RenderAutoCrystal(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (autoCrystalX) RenderAutoCrystalX(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (crystalChams) RenderCrystalChamsOverlay(draw_list, CameraPos, currentFov, currentViewMatrix);
                        if (charms) RenderCharmsOverlay(draw_list);
                        RenderVfx(draw_list);
                        RenderCpvpDefense(draw_list);
                        RenderCpvpAuras(draw_list);
                        RenderPacketMine(draw_list);
                        RenderAutoTrap(draw_list);
                        RenderAutoAnchor(draw_list);
                        RenderAutoBed(draw_list);
                        RenderAutoCity(draw_list);
                        RenderPistonCrystal(draw_list);
                        RenderExBursts(draw_list);
                    }
                }
			} else {
				RenderShulkerPreview(ImGui::GetForegroundDrawList());
			}
        }
	}

    // RGB de los chams: sigue la paleta compartida (flow o arcoiris).
    if (enableRainbow || enableRainbowWall) {
        ImVec2 sample(screenWidth * 0.5f, screenHeight * 0.5f);
        ImVec4 animated = visualColorMode == 1 ? GatyoFlowAt(sample.x, sample.y) : GatyoRainbowAt(sample.x, sample.y);
        if (enableRainbow) visibleColor = ImVec4(animated.x, animated.y, animated.z, visibleColor.w);
        if (enableRainbowWall) inWallColor = ImVec4(animated.x, animated.y, animated.z, inWallColor.w);
    }
    VfxOnOverlayFrame();  // color del brillo para el render del juego (tambien con el inventario abierto)
    performRGBChange();
    Patches();
	if (!useGeyserCooldown) TickFunctions();
}
