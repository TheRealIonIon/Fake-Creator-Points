#include <Geode/Geode.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/GJScoreCell.hpp>
#include <Geode/modify/GJRequestCell.hpp>
#include <Geode/modify/GJCompactUserCell.hpp>
#include <Geode/modify/FriendsProfilePage.hpp>

using namespace geode::prelude;

static int getCreatorPointCount(GJUserScore* userScore) {
	auto accID = numToString(userScore->m_accountID);

	if (Mod::get()->hasSavedValue(accID)) {
		return Mod::get()->getSavedValue<int>(accID);
	}
	
	return userScore->m_creatorPoints;
}

class EditCreatorPointsPopup : public Popup {
protected:
	int m_accountID = 0;
	std::string m_defaultValue;
	TextInput* m_textBox = nullptr;

	bool init(GJUserScore* userScore) {
		if (!Popup::init(200.f, 150.f)) return false;
		this->setID("EditCreatorPointsPopup");
		m_accountID = userScore->m_accountID;

		auto initVal = numToString(getCreatorPointCount(userScore));
		m_defaultValue = numToString(userScore->m_creatorPoints);

		m_textBox = TextInput::create(100.f, numToString(m_defaultValue));
		this->setTitle("Edit Creator Points Count", "goldFont.fnt", 1.f, 30.f);

		if (initVal != m_defaultValue) m_textBox->setString(initVal);
		m_textBox->setFilter("0123456789");
		m_textBox->setNumericMode(true);
		m_textBox->setMaxCharCount(9);

		auto saveBtn = CCMenuItemSpriteExtra::create(
			ButtonSprite::create("Apply", "goldFont.fnt", "GJ_button_01.png", 0.8f),
			this, menu_selector(EditCreatorPointsPopup::onSave)
		);

		auto clearBtn = CCMenuItemSpriteExtra::create(
			CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png"),
			this, menu_selector(EditCreatorPointsPopup::onClear)
		);

		clearBtn->setScale(0.875f);
		clearBtn->m_baseScale = 0.875f;

		m_mainLayer->addChildAtPosition(m_textBox, Anchor::Center, { 0.f, 5.f });
		m_buttonMenu->addChildAtPosition(saveBtn, Anchor::Center, { 0.f, -45.f });
		m_buttonMenu->addChildAtPosition(clearBtn, Anchor::TopRight, { -2.5f, -2.5f});

		auto leftArrow = CCMenuItemSpriteExtra::create(
			CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
			this, menu_selector(EditCreatorPointsPopup::onDecrement)
		);

		auto rightArrow = CCMenuItemSpriteExtra::create(
			CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
			this, menu_selector(EditCreatorPointsPopup::onIncrement)
		);

		rightArrow->getChildByType<CCSprite>()->setFlipX(true);
		m_buttonMenu->addChildAtPosition(leftArrow, Anchor::Center, { -75.f, 5.f });
		m_buttonMenu->addChildAtPosition(rightArrow, Anchor::Center, { 75.f, 5.f });

		return true;
	}

	void onSave(CCObject* saveBtn) {
		auto finalValue = m_textBox->getString();
		if (finalValue.empty()) finalValue = m_defaultValue;

		if (finalValue != m_defaultValue) {
			auto intVal = numFromString<int>(finalValue).unwrapOr(0);
			Mod::get()->setSavedValue(numToString(m_accountID), intVal);
		} else Mod::get()->getSaveContainer().erase(numToString(m_accountID));

		auto profilePopup = CCScene::get()->getChildByType<ProfilePage>();
		profilePopup->userInfoChanged(profilePopup->m_score);

		this->keyBackClicked();
	}

	void onClear(CCObject* clearBtn) {
		m_textBox->setString("");
	}

	void onDecrement(CCObject* leftArrow) {
		auto curVal = numFromString<int>(m_textBox->getString()).unwrapOr(0);
		if (curVal > 0) m_textBox->setString(numToString(curVal - 1));
	}	
	
	void onIncrement(CCObject* rightArrow) {
		auto curVal = numFromString<int>(m_textBox->getString()).unwrapOr(0);
		if (curVal < 999999999) m_textBox->setString(numToString(curVal + 1));
	}

public:
	static EditCreatorPointsPopup* create(GJUserScore* userScore) {
		auto customPopup = new EditCreatorPointsPopup();

		if (customPopup && customPopup->init(userScore)) {
			customPopup->autorelease();
			return customPopup;
		}

		delete customPopup;
		return nullptr;
	}
};

class $modify(CustomProfilePage, ProfilePage) {
	void loadPageFromUserInfo(GJUserScore* userScore) {
		auto oldPts = userScore->m_creatorPoints;
		auto newPts = getCreatorPointCount(userScore);

		userScore->m_creatorPoints = newPts;
		ProfilePage::loadPageFromUserInfo(userScore);

		userScore->m_creatorPoints = oldPts;
		if (userScore->m_accountID == 0) return;

		auto leftMenu = m_mainLayer->getChildByID("bottom-menu");
		if (!leftMenu || leftMenu->getChildByID("edit-creator-points-button")) return;

		auto hammerSpr = CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png");
		auto accountSpr = AccountButtonSprite::create(hammerSpr, AccountBaseColor::Purple);

		if (!m_ownProfile) accountSpr->setScale(0.75f);

		auto editBtn = CCMenuItemSpriteExtra::create(
			accountSpr, this,
			menu_selector(CustomProfilePage::onEditCreatorPoints)
		);

		editBtn->setID("edit-creator-points-button");
		leftMenu->addChild(editBtn, -1);
		leftMenu->updateLayout();
	}

	void userInfoChanged(GJUserScore* userScore) {
		auto oldPts = userScore->m_creatorPoints;
		auto newPts = getCreatorPointCount(userScore);

		userScore->m_creatorPoints = newPts;		
		ProfilePage::userInfoChanged(userScore);
		userScore->m_creatorPoints = oldPts;

		auto frPage = CCScene::get()->getChildByType<FriendsProfilePage>();
		if (frPage) frPage->userListChanged(frPage->m_users, frPage->m_type);

		auto reqPage = CCScene::get()->getChildByType<FRequestProfilePage>();
		if (reqPage) reqPage->loadPage(reqPage->m_page);

		auto searchPage = CCScene::get()->getChildByType<LevelBrowserLayer>();
		if (searchPage) searchPage->loadPage(searchPage->m_searchObject);

		auto lbPage = CCScene::get()->getChildByType<LeaderboardsLayer>();
		if (lbPage) lbPage->setupLevelBrowser(lbPage->m_userScores);
	}

	void onEditCreatorPoints(CCObject* editBtn) {
		EditCreatorPointsPopup::create(m_score)->show();
	}
};

class $modify(GJScoreCell) {
	void loadFromScore(GJUserScore* userScore) {
		auto oldPts = userScore->m_creatorPoints;
		auto newPts = getCreatorPointCount(userScore);

		userScore->m_creatorPoints = newPts;
		GJScoreCell::loadFromScore(userScore);
		userScore->m_creatorPoints = oldPts;
	}
};

class $modify(GJRequestCell) {
	void loadFromScore(GJUserScore* userScore) {
		auto oldPts = userScore->m_creatorPoints;
		auto newPts = getCreatorPointCount(userScore);

		userScore->m_creatorPoints = newPts;
		GJRequestCell::loadFromScore(userScore);
		userScore->m_creatorPoints = oldPts;
	}
};

class $modify(GJCompactUserCell) {
	void loadFromScore(GJUserScore* userScore) {
		auto oldPts = userScore->m_creatorPoints;
		auto newPts = getCreatorPointCount(userScore);

		userScore->m_creatorPoints = newPts;
		GJCompactUserCell::loadFromScore(userScore);
		userScore->m_creatorPoints = oldPts;
	}
};

class $modify(FriendsProfilePage) {
	void getUserListFinished(CCArray* scoreList, UserListType listType) {
		for (auto i = 0; i < scoreList->count(); i++) {
			auto userScore = typeinfo_cast<GJUserScore*>(scoreList->objectAtIndex(i));
			if (userScore) userScore->m_creatorPoints = getCreatorPointCount(userScore);
		}

		FriendsProfilePage::getUserListFinished(scoreList, listType);
	}

	void userListChanged(CCArray* scoreList, UserListType listType) {
		for (auto i = 0; i < scoreList->count(); i++) {
			auto userScore = typeinfo_cast<GJUserScore*>(scoreList->objectAtIndex(i));
			if (userScore) userScore->m_creatorPoints = getCreatorPointCount(userScore);
		}

		FriendsProfilePage::userListChanged(scoreList, listType);
	}
};