#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/IApp.h"
#include "core/util/CommandLineArgs.h"
#include "SqliteDb.h"

class SqliteApp : public rigkit::IApp {
  public:
	struct Note {
		int id = 0;
		std::string title;
		std::string body;
		std::int64_t updated = 0;
	};

	SqliteApp();

	void parseCommandLineArgs(const rigkit::CommandLineArgs& args) override;
	void setup() override;
	void update(float) override {}
	void draw() override {}
	void exit() override;

	const std::vector<Note>& notes() const { return m_notes; }
	int selectedId() const { return m_selectedId; }
	const std::string& draftTitle() const { return m_draftTitle; }
	const std::string& draftBody() const { return m_draftBody; }
	std::string& draftTitle() { return m_draftTitle; }
	std::string& draftBody() { return m_draftBody; }
	bool dirty() const { return m_dirty; }
	void markDirty();

	bool selectNote(int id);
	bool newNote();
	bool saveSelected();
	bool deleteSelected();
	const std::string& dbError() const { return m_db.lastError(); }

  private:
	void bootstrapPacks();
	void setupUi();
	bool openDb();
	bool ensureSchema();
	bool reloadNotes();
	bool seedIfEmpty();
	bool runSmoke();
	const Note* findNote(int id) const;

	bool m_smoke = false;
	rig::sqlite::Db m_db;
	std::vector<Note> m_notes;
	int m_selectedId = 0;
	std::string m_draftTitle;
	std::string m_draftBody;
	bool m_dirty = false;
};
