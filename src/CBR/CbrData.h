#pragma once
#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>
#include <boost/serialization/vector.hpp>
#include <unordered_map>
#include "Metadata.h"
#include "CbrReplayFile.h"
#include <utility>  // std::forward
#include "ComparisonFunction.h"
#include "CbrSearchTree.h"
#include "Personality.h"
#include "Learning.h"
#include "ComboRoutes.h"

class CbrData {
private:
    friend class boost::serialization::access;

    CbrSearchTree Searchtree;
    std::string playerName;
    std::string characterName;
    int characterIndex = -1;

    std::vector<CbrReplayFile> replayFiles;
    CbrReplayFile instantLearnReplay;

    int activeReplay = -1;
    int activeCase = -1;
    int activeFrame = -1;
    bool invertCurCase = false;
    bool activeInstantLearn = false;

    bool enabled = false;
    std::string caseSwitchReason = "";

    bestCaseSelector caseSelector = {};

    
public:
    int debugCounter = 0;
    int framesActive = 0;
    // Play style, not saved in the bot file
    int style = 0;
    int rolledStyle = 0;
    int styleStrength = 100; // how strongly the style counts, 0 to 100
    int lastStyle = 0;       // the style in use right now, after Random and Auto are settled
    int autoState = 0;
    // Per bot, so two bots can't share each other's state
    bool transitionWaiting = false;
    size_t transitionState = 0;
    int lastInput = 5;
    // Guard assist: chance in percent to block an incoming attack
    int guard = 0;
    int threatFrames = 0;
    // How much the bot avoids passive play, 0 to 100
    int drive = 0;
    int backFrames = 0;
    Learner learner; // ratings are saved beside the bot file, not inside it
    ComboRunner combos;
    bool guardRolled = false;
    costWeights costs;
    std::array<float, 200> curCosts;
    std::string debugText = "";
    std::vector<std::string> debugTextArr = {};
    template<class Archive>
    void serialize(Archive& a, const unsigned version) {
        switch (version) {
        case 0:
            a& playerName& characterName& replayFiles& activeReplay& activeCase& activeFrame& invertCurCase& enabled;
            break;
        case 3:
            a & playerName & characterName & replayFiles & activeReplay & activeCase & activeFrame & invertCurCase & enabled & Searchtree;
            break;
        default:
            a& playerName& characterName& replayFiles& activeReplay& activeCase& activeFrame& invertCurCase& enabled;
            break;
        }
        }
    CbrData();
    //player name,  characterName
    CbrData::CbrData(std::string n, std::string p1, int charId);
    
    std::string getCharName();
    void setCharName(std::string);
    std::string getPlayerName();
    int getReplayCount();
    void setEnabled(bool);
    void setPlayerName(std::string name);
    bool getEnabled();
    void AddReplay(CbrReplayFile&);
    bestCaseSelector& CbrData::FindBestCaseInTree(Metadata* curCase);
    void deleteReplays(int start, int end);
    // Throws away broken data and the stored search index, then indexes again
    void repair();
    void rebuildTree();

    void CbrData::deleteLastReplay();

    std::vector<CbrReplayFile>* getReplayFiles();
    CbrReplayFile* getLastReplay();
    int CBRcomputeNextAction(Metadata*);
    int decideInput(Metadata*);
    bool noTaunts = true;
    int chooseInput(Metadata*);
    unsigned long long recordedFollowUp(const std::string& starter);
    int inverseInput(int);
    bool switchCaseCheck(Metadata* curGamestate, CbrReplayFile& replay);

    void CbrData::resetCbr();
    
    std::string CbrData::compareRandomCases();
    float CbrData::comparisonFunctionCaseDifference(Metadata* curGamestate, Metadata* caseGamestate, CbrReplayFile& caseReplay, CbrReplayFile& curReplay, CbrCase* caseData, CbrCase* curData, int CaseReplayIndex, int CaseCaseIndex, int curReplayIndex, int curCaseIndex);

    //float CbrData::comparisonFunction(Metadata* curGamestate, Metadata* caseGamestate, CbrReplayFile& caseReplay, CbrCase* caseData, int CaseReplayIndex, int CaseCaseIndex, bool nextCaseCheck);
    //float CbrData::comparisonFunctionDebug(Metadata* curGamestate, Metadata* caseGamestate, CbrReplayFile& caseReplay, CbrCase* caseData, int CaseReplayIndex, int CaseCaseIndex, bool nextCaseCheck);
    //float CbrData::comparisonFunctionSlow(Metadata* curGamestate, Metadata* caseGamestate, CbrReplayFile& caseReplay, CbrCase* caseData, int replayIndex, int caseIndex, bool nextCaseCheck);
    //float CbrData::comparisonFunctionSlowDebug(Metadata* curGamestate, Metadata* caseGamestate, CbrReplayFile& caseReplay, CbrCase* caseData, int replayIndex, int caseIndex, bool nextCaseCheck);

    void CbrData::debugPrint(Metadata* curM, int nextCI, int bestCI, int nextRI, int bestRI, std::vector<debugCaseIndex>& dci, int FinalBestRI, int FinalBestCI, CbrReplayFile& nextReplayFile, CbrReplayFile& bestReplayFile, bool nextInstantLearnSameReplay, bool bestInstantLearnSameReplay);
    std::string debugPrintCompValues(CbrCase* nextC, Metadata* curM);
    float comboSpecificComp(Metadata* curGamestate, Metadata* caseGamestate, bool print);   
    int CbrData::makeCharacterID(std::string charName);
    int CbrData::getCharacterIndex();
    
    recurseHelperMapping CbrData::findBestHelperMapping(std::vector<HelperMapping>& hMap, std::unordered_map<int, int>& usedUpCaseIndex, std::unordered_map<int, int>& usedUpCurIndex, int depth);
    void CbrData::resetReplayVariables();
    void setInstantLearnReplay(CbrReplayFile&);
    CbrReplayFile* CbrData::getInstantLearnReplay();
    void resetInstantLearning();

    void CbrData::generateTreeFromOldReplay();
    void CbrData::generateTreeFromOldReplayInRange(int start, int end);
};
BOOST_CLASS_VERSION(CbrData, 3)