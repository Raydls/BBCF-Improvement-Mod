#include "CbrServerWindow.h"

#include "CBR/CharacterStorage.h"
#include "Core/interfaces.h"
#include "Core/Settings.h"
#include "Core/utils.h"
#include "Game/gamestates.h"
#include "Overlay/NotificationBar/NotificationBar.h"
#include "Overlay/WindowManager.h"
#include "Overlay/Window/HitboxOverlay.h"
#include "CBR/json.hpp"
#include <Overlay/imgui_utils.h>
#include "IWindow.h"
#include <map>
#include <set>

using json = nlohmann::json;

json serverJsonData = NULL;
json localJsonData = NULL;
char uploader[128] = "";
char playerName[128] = "";
char player_character[128] = "";
char opponent_character[128] = "";
char replay_count_min[128] = "";



namespace {
	std::set<std::string> mergePicks;
	char mergeName[64] = "";

	// Palette, style and sliders for a bot file, loaded or not
	void ShowFileProfile(const std::string& path) {
		static std::map<std::string, int> characterIds;
		if (ImGui::Button("Profile")) {
			if (characterIds.count(path) == 0) {
				auto data = g_interfaces.cbrInterface.LoadCbrDataNoThread(path);
				auto* replays = data.getReplayFiles();
				characterIds[path] = data.getPlayerName() == "-1" || replays->empty() ? -1 : (*replays)[0].getCharIds()[0];
			}
			ImGui::OpenPopup("file_profile");
		}
		if (!ImGui::BeginPopup("file_profile")) { return; }

		auto profile = readBotProfile(path);
		bool changed = false;
		ImGui::PushItemWidth(130);

		int character = characterIds[path];
		if (g_interfaces.pPaletteManager && character >= 0 && !isCharacterIndexOutOfBound(character)) {
			auto& palettes = g_interfaces.pPaletteManager->GetCustomPalettesVector()[character];
			if (ImGui::TreeNode("palettes", "Palette: %s", profile.palette.empty() ? "(unchanged)" : profile.palette.c_str())) {
				ImGui::BeginChild("palette_list", ImVec2(220, 120), true);
				for (int i = 0; i < static_cast<int>(palettes.size()); ++i) {
					ImGui::PushID(i);
					if (ImGui::Selectable(palettes[i].palInfo.palName, profile.palette == palettes[i].palInfo.palName,
						ImGuiSelectableFlags_DontClosePopups)) {
						profile.palette = palettes[i].palInfo.palName;
						changed = true;
					}
					ImGui::PopID();
				}
				ImGui::EndChild();
				ImGui::TreePop();
			}
		}
		changed |= ImGui::Combo("Style", &profile.style, Personality::comboItems);
		if (profile.style != 0) { changed |= ImGui::SliderInt("Style strength", &profile.strength, 0, 100); }
		changed |= ImGui::SliderInt("Guard %", &profile.guard, 0, 100);
		changed |= ImGui::SliderInt("Proactive %", &profile.drive, 0, 100);
		bool learning = profile.learn != 0;
		if (ImGui::Checkbox("Self-learn", &learning)) {
			profile.learn = learning;
			changed = true;
		}
		changed |= ImGui::SliderInt("Variety %", &profile.variety, 5, 50);
		bool routes = profile.combos != 0;
		if (ImGui::Checkbox("Combo routes", &routes)) {
			profile.combos = routes;
			changed = true;
		}
		ImGui::PopItemWidth();
		ImGui::TextDisabled("Saved automatically");
		if (ImGui::TreeNode("Stats")) {
			BotStats stats;
			stats.load(path);
			for (const auto& line : stats.lines()) {
				ImGui::TextUnformatted(line.c_str());
			}
			int attempts = 0, completed = 0;
			std::ifstream combo(path + ".combo");
			if (combo >> attempts >> completed) {
				ImGui::Text("Combo routes finished %d of %d", completed, attempts);
			}
			ImGui::TreePop();
		}

		if (changed) {
			writeBotProfile(path, profile);
			g_interfaces.cbrInterface.profileChanged(path);
		}
		ImGui::EndPopup();
	}
}

void CbrServerWindow::Draw()
{
	if (g_interfaces.cbrInterface.playerID == "") {
		g_interfaces.cbrInterface.playerID = g_interfaces.cbrInterface.GetPlayerID();
	}

	//Resetting window LoadNr variable when not in a match to prevent loading while in menu.
	if (!isInMatch() || !(*g_gameVals.pGameMode == GameMode_Training || *g_gameVals.pGameMode == GameMode_Versus ||
		*g_gameVals.pGameMode == GameMode_Online))
	{
		g_interfaces.cbrInterface.windowLoadNr = -1;
	}
	DrawImGuiSection();
}


void CbrServerWindow::DrawImGuiSection()
{
	//ImGui::Text("Update old data to add Metadata. Crashes if you have new data already:");
	//if (ImGui::Button("Update Old Data")) { g_interfaces.cbrInterface.UpdateOldCbrMetadata(); }

	threadReturnCheck();

	ImGui::VerticalSpacing(5);

	ImGui::AlignTextToFramePadding();
	ImGui::PushItemWidth(80);

	if (g_interfaces.cbrInterface.windowLoadNr == 0 && !g_interfaces.player1.IsCharDataNullPtr()) {
		strcpy(player_character, g_interfaces.player1.GetData()->char_abbr);
	}
	if (g_interfaces.cbrInterface.windowLoadNr == 1 && !g_interfaces.player2.IsCharDataNullPtr()) {
		strcpy(player_character, g_interfaces.player2.GetData()->char_abbr);
	}
	if (ImGui::TreeNode("Filters")) {
		ImGui::PushItemWidth(120);
		ImGui::InputText("Uploader", uploader, IM_ARRAYSIZE(uploader));
		ImGui::InputText("Player name", playerName, IM_ARRAYSIZE(playerName));
		ImGui::InputText("Character", player_character, IM_ARRAYSIZE(player_character));
		ImGui::InputText("Opponent", opponent_character, IM_ARRAYSIZE(opponent_character));
		ImGui::InputText("Min replays", replay_count_min, IM_ARRAYSIZE(replay_count_min));
		ImGui::PopItemWidth();
		ImGui::TextDisabled("Press Update to apply");
		ImGui::TreePop();
	}
	
	auto j4 = threadDownloadCharData(false, "");
	if (j4 != NULL) {
		std::string data = j4.at("data");
		auto cbrData = ConvertCbrDataFromBase64(data);
		j4 = NULL;
		g_interfaces.cbrInterface.SaveCbrDataThreaded(cbrData, true);
	}


	if (ImGui::CollapsingHeader("Server Data")) {
		//-----------------------------------------------------------

		if (g_interfaces.cbrInterface.playerID == "") {
			ImGui::TextDisabled("Login to netplay mode to access the online database");
			setUpdateServerWindow(true);
			json serverJsonData = NULL;

		}
		else {
			auto bufferData = threadDownloadFilteredData(updateServerWindow(true), uploader, playerName, player_character, opponent_character, replay_count_min);

			if (bufferData != NULL) { serverJsonData = bufferData; }

			if (isCbrServerBusy() || g_interfaces.cbrInterface.threadActiveCheck()) {
				ImGui::TextDisabled("Loading data please wait");
			}
			else {
				/*if (ImGui::Button("Update"))
				{
					auto bufferData = threadDownloadData(true);
					if (bufferData != NULL) { serverJsonData = bufferData; }
				}ImGui::SameLine();*/
				if (ImGui::Button("Update")) {
					auto bufferData = threadDownloadFilteredData(true, uploader, playerName, player_character, opponent_character, replay_count_min);
					if (bufferData != NULL) { serverJsonData = bufferData; }
				}ImGui::SameLine();
				/*if (ImGui::Button("TestPost"))
				{
					//'{ "player_id": "player_id", "player_name": "player_name", "player_character": "player_character", "opponent_character": "opponent_character", "replay_count": 42, "data": "aGVsbG8gd29ybGQK" }'
					g_interfaces.cbrInterface.EndCbrActivities();
					g_interfaces.cbrInterface.setCbrData(g_interfaces.cbrInterface.LoadCbrData(g_interfaces.cbrInterface.playerName, g_interfaces.player1.GetData()->char_abbr), 0);
					auto test = g_interfaces.cbrInterface.getCbrData(0);
					auto test2 = ConvertCbrDataToBase64(*test);
					json j2 = {
					  {"player_id", "player_id"},
					  {"player_name", "KDing2"},
					  {"player_character", "player_character"},
					  {"opponent_character", "opponent_character"},
					  {"replay_count", 42},
					  {"data", test2},
					};
					threadUploadCharData(j2);

				}*/
				//-----------------------------------------------------------
				ImGui::Text("Server Data:");
				if (serverJsonData != NULL) {
					for (int it = 0; it < serverJsonData.size(); ++it) {
						std::string botName = serverJsonData[it].at("player_name");
						std::string botChar = serverJsonData[it].at("player_character");
						std::string owner = serverJsonData[it].at("player_id");
						std::string opponents = serverJsonData[it].at("opponent_character");
						int replayCount = serverJsonData[it].at("replay_count");
						std::string label = botChar + "  " + botName + "  (" + std::to_string(replayCount) + ")";
						bool removed = false;
						ImGui::PushID(1000 + it);
						if (ImGui::TreeNode("bot", "%s", label.c_str())) {
							ImGui::TextWrapped("Uploader: %s", owner.c_str());
							ImGui::TextWrapped("Faced: %s", opponents.c_str());
							if (ImGui::Button("Download")) {
								std::string public_id = serverJsonData[it].at("public_id");
								auto bufferJson = threadDownloadCharData(!isCbrServerActivityHappening(), public_id);
								if (bufferJson != NULL) {
									std::string data = bufferJson.at("data");
									auto cbrData = ConvertCbrDataFromBase64(data);
									g_interfaces.cbrInterface.SaveCbrDataThreaded(cbrData, true);
								}
							}
							if (owner == g_interfaces.cbrInterface.playerID || g_interfaces.cbrInterface.playerID == "KDing") {
								ImGui::SameLine();
								if (ImGui::Button("Delete")) {
									std::string public_id = serverJsonData[it].at("public_id");
									threadDeleteCharData(true, public_id);
									removed = true;
								}
							}
							ImGui::TreePop();
						}
						ImGui::PopID();
						if (removed) {
							serverJsonData.erase(serverJsonData.begin() + it);
							break;
						}
					}
				}
				ImGui::Separator();
			}
		}

		
	}
	else {
		setUpdateServerWindow(true);
		json serverJsonData = NULL;
	}
	//-----------------------------------------------------------
	if (g_interfaces.cbrInterface.windowReload == true) {
		setUpdateLocalWindow(true);
		g_interfaces.cbrInterface.windowReload = false;
		ImGui::GetStateStorage()->SetInt(ImGui::GetID("Local Data"), 1);
	}
	if (ImGui::CollapsingHeader("Local Data")) {

		auto bufferData = threadGetLocalMetadata(updateLocalWindow(true) , playerName, player_character, opponent_character, replay_count_min);
		if (bufferData != NULL) {
			localJsonData = bufferData;
		}


		if (isCbrLocalDataUpdating() || g_interfaces.cbrInterface.threadActiveCheck()) {
			ImGui::TextDisabled("Loading data please wait");
		}
		else {
			if (ImGui::Button("Update Local")) {
				auto bufferData = threadGetLocalMetadata(true, playerName, player_character, opponent_character, replay_count_min);
				if (bufferData != NULL) {
					localJsonData = bufferData;
				}
			}ImGui::SameLine();
			ImGui::Text("Local Data:");
			if (g_interfaces.cbrInterface.playerID == "") {
				ImGui::SameLine();
				ImGui::TextDisabled("(netplay login needed to upload)");
			}
			ImGui::Separator();
			if (localJsonData != NULL) {
				for (int it = 0; it < localJsonData.size(); ++it) {
					std::string botName = localJsonData[it].at("player_name");
					std::string botChar = localJsonData[it].at("player_character");
					std::string opponents = localJsonData[it].at("opponent_character");
					std::string path = localJsonData[it].at("path");
					int replayCount = localJsonData[it].at("replay_count");
					std::string label = botChar + "  " + botName + "  (" + std::to_string(replayCount) + ")";
					if (mergePicks.count(path) != 0) { label += "  [merge]"; }

					bool removed = false;
					ImGui::PushID(it);
					// The most used action stays on the bot's own line
					if (g_interfaces.cbrInterface.windowLoadNr >= 0) {
						if (ImGui::Button("Load")) {
							g_interfaces.cbrInterface.LoadCbrData(path, true, g_interfaces.cbrInterface.windowLoadNr);
							Close();
						}
						ImGui::SameLine();
					}
					if (ImGui::TreeNode("bot", "%s", label.c_str())) {
						ImGui::TextWrapped("Faced: %s", opponents.c_str());
						ShowFileProfile(path);
						ImGui::SameLine();
						bool picked = mergePicks.count(path) != 0;
						if (ImGui::Checkbox("Merge", &picked)) {
							if (!picked) { mergePicks.erase(path); }
							else if (mergePicks.size() < 2) { mergePicks.insert(path); }
						}
						if (g_interfaces.cbrInterface.windowLoadNr >= 0) {
							if (ImGui::Button("Load+Merge")) {
								g_interfaces.cbrInterface.MergeCbrDataThreaded(path, true, g_interfaces.cbrInterface.windowLoadNr);
								Close();
							}
							ImGui::SameLine();
						}
						if (g_interfaces.cbrInterface.playerID != "") {
							if (ImGui::Button("Upload")) {
								g_interfaces.cbrInterface.EndCbrActivities();
								g_interfaces.cbrInterface.LoadAndUploadDataThreaded(path, true);
							}
							ImGui::SameLine();
						}
						if (ImGui::Button("Delete")) { ImGui::OpenPopup("confirm_delete_bot"); }
						if (ImGui::BeginPopup("confirm_delete_bot")) {
							ImGui::Text("Delete this bot?");
							if (ImGui::Button("Yes, delete")) {
								if (remove(path.c_str()) == 0) {
									remove(metaDataFilepathRename(path).c_str());
									remove((path + ".bak").c_str());
									remove((path + ".profile").c_str());
									remove((path + ".learn").c_str());
									remove((path + ".stats").c_str());
									remove((path + ".combo").c_str());
									mergePicks.erase(path);
									removed = true;
								}
								ImGui::CloseCurrentPopup();
							}
							ImGui::EndPopup();
						}
						ImGui::TreePop();
					}
					ImGui::PopID();
					if (removed) {
						localJsonData.erase(localJsonData.begin() + it);
						break;
					}
				}
			}
			ImGui::Separator();

			if (mergePicks.size() == 2) {
				ImGui::Text("Merge the best half of each:");
				ImGui::PushItemWidth(150);
				ImGui::InputText("New bot name", mergeName, IM_ARRAYSIZE(mergeName));
				ImGui::PopItemWidth();
				for (char* c = mergeName; *c; ++c) {
					if (strchr("\\/:*?\"<>|", *c)) { *c = '_'; }
				}
				if (mergeName[0] != '\0' && ImGui::Button("Merge into new bot")) {
					auto first = *mergePicks.begin();
					auto second = *mergePicks.rbegin();
					if (g_interfaces.cbrInterface.mergeBestHalves(first, second, mergeName)) {
						mergePicks.clear();
						mergeName[0] = '\0';
						g_interfaces.cbrInterface.windowReload = true;
					}
				}
			}
			else {
				ImGui::TextWrapped("To combine two bots, open each and tick Merge.");
			}
		}

	}
	else {
		setUpdateLocalWindow(true);
		json localJsonData = NULL;
	}


}

void CbrServerWindow::Update()
{
	g_interfaces.cbrInterface.clearThreads();
	if (!m_windowOpen)
	{
		
		endAllThreads();
		return;
	}

	BeforeDraw();

	ImGui::Begin(m_windowTitle.c_str(), GetWindowOpenPointer(), m_windowFlags);
	Draw();
	ImGui::End();

	AfterDraw();
}