#include "app.h"

#include "rendering/U_gladGlfw.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "core/util/AppPaths.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/MWindow.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigProject/src/rigProject.h"
#include "packs/rigSystems/src/rigSystems.h"
#include "NotesWindow.h"
#include "imgui_internal.h"
#include "rigSQLite.h"

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <spdlog/spdlog.h>

namespace {

using V = rig::sqlite::Value;

const char* kWelcomeTitle = "Welcome";
const char* kWelcomeBody = "This example is a small notes app on rigSQLite.\n"
						   "\n"
						   "Notes live in <exeDir>/data/sqlite/demo.sqlite.\n"
						   "\n"
						   "- New creates a row\n"
						   "- Edits save when you switch notes, press Ctrl+S, or click Save\n"
						   "- Delete removes the selected row\n"
						   "\n"
						   "Bodies are plain text. A markdown preview would come from a separate "
						   "present pack, not from this database helper.\n";

std::int64_t nowUnix() {
	return static_cast<std::int64_t>(std::time(nullptr));
}

} // namespace

SqliteApp::SqliteApp() {
	window().width = 960;
	window().height = 640;
	window().title = "rigSQLite - notes";
	settings().appName = "sqlite";
}

void SqliteApp::parseCommandLineArgs(const rigkit::CommandLineArgs& args) {
	rigkit::IApp::parseCommandLineArgs(args);
	if (args.hasFlag("smoke-sqlite")) {
		m_smoke = true;
	}
	if (args.hasFlag("help") || args.hasFlag("h")) {
		std::cout << "sqlite - rigSQLite notes app\n\n"
				  << "  --smoke-sqlite    Open db, insert, query, update, delete, exit\n"
				  << "  --help\n";
		std::exit(0);
	}
}

void SqliteApp::bootstrapPacks() {
	auto* packs = getEngine()->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rigProject>();
	packs->registerPack<rigkit::rigImGui>();
	packs->registerPack<rigkit::rigSQLite>();
	packs->initAll();
	packs->setupAll();
}

bool SqliteApp::openDb() {
	const std::string path = AppPaths::joinPath(AppPaths::getDataDir(), "sqlite/demo.sqlite");
	if (!m_db.open(path)) {
		spdlog::error("sqlite: open failed: {}", m_db.lastError());
		return false;
	}
	if (!ensureSchema()) {
		spdlog::error("sqlite: schema failed: {}", m_db.lastError());
		return false;
	}
	return reloadNotes();
}

bool SqliteApp::ensureSchema() {
	if (!m_db.exec("CREATE TABLE IF NOT EXISTS notes ("
				   "id INTEGER PRIMARY KEY,"
				   "title TEXT NOT NULL DEFAULT '',"
				   "body TEXT NOT NULL,"
				   "updated INTEGER NOT NULL DEFAULT 0)")) {
		return false;
	}

	std::vector<rig::sqlite::Row> info;
	if (!m_db.query("PRAGMA table_info(notes)", info)) {
		return false;
	}
	bool hasTitle = false;
	bool hasUpdated = false;
	for (const auto& row : info) {
		if (row.cols.size() < 2) {
			continue;
		}
		if (row.cols[1] == "title") {
			hasTitle = true;
		}
		if (row.cols[1] == "updated") {
			hasUpdated = true;
		}
	}
	if (!hasTitle && !m_db.exec("ALTER TABLE notes ADD COLUMN title TEXT NOT NULL DEFAULT ''")) {
		return false;
	}
	if (!hasUpdated &&
		!m_db.exec("ALTER TABLE notes ADD COLUMN updated INTEGER NOT NULL DEFAULT 0")) {
		return false;
	}
	return true;
}

bool SqliteApp::reloadNotes() {
	m_notes.clear();
	std::vector<rig::sqlite::Row> rows;
	if (!m_db.query("SELECT id, title, body, updated FROM notes ORDER BY updated DESC, id DESC",
					rows)) {
		spdlog::error("sqlite: query failed: {}", m_db.lastError());
		return false;
	}
	for (const auto& row : rows) {
		if (row.cols.size() < 4) {
			continue;
		}
		Note n;
		n.id = std::stoi(row.cols[0]);
		n.title = row.cols[1];
		n.body = row.cols[2];
		n.updated = row.cols[3].empty() ? 0 : std::stoll(row.cols[3]);
		m_notes.push_back(std::move(n));
	}
	return true;
}

const SqliteApp::Note* SqliteApp::findNote(int id) const {
	for (const auto& n : m_notes) {
		if (n.id == id) {
			return &n;
		}
	}
	return nullptr;
}

void SqliteApp::markDirty() {
	m_dirty = true;
}

bool SqliteApp::selectNote(int id) {
	if (id == m_selectedId) {
		return true;
	}
	if (m_dirty && !saveSelected()) {
		return false;
	}
	m_selectedId = id;
	m_dirty = false;
	if (const Note* n = findNote(id)) {
		m_draftTitle = n->title;
		m_draftBody = n->body;
	} else {
		m_selectedId = 0;
		m_draftTitle.clear();
		m_draftBody.clear();
	}
	return true;
}

bool SqliteApp::newNote() {
	if (m_dirty && !saveSelected()) {
		return false;
	}
	const std::int64_t now = nowUnix();
	if (!m_db.exec("INSERT INTO notes(title, body, updated) VALUES (?, ?, ?)",
				   {V::t("Untitled"), V::t(""), V::i(now)})) {
		return false;
	}
	const int id = static_cast<int>(m_db.lastInsertId());
	if (!reloadNotes()) {
		return false;
	}
	m_selectedId = id;
	m_draftTitle = "Untitled";
	m_draftBody.clear();
	m_dirty = false;
	return true;
}

bool SqliteApp::saveSelected() {
	if (m_selectedId == 0) {
		return true;
	}
	if (!m_db.exec("UPDATE notes SET title=?, body=?, updated=? WHERE id=?",
				   {V::t(m_draftTitle), V::t(m_draftBody), V::i(nowUnix()), V::i(m_selectedId)})) {
		return false;
	}
	m_dirty = false;
	return reloadNotes();
}

bool SqliteApp::deleteSelected() {
	if (m_selectedId == 0) {
		return true;
	}
	if (!m_db.exec("DELETE FROM notes WHERE id=?", {V::i(m_selectedId)})) {
		return false;
	}
	m_selectedId = 0;
	m_draftTitle.clear();
	m_draftBody.clear();
	m_dirty = false;
	if (!reloadNotes()) {
		return false;
	}
	if (!m_notes.empty()) {
		return selectNote(m_notes.front().id);
	}
	return true;
}

bool SqliteApp::seedIfEmpty() {
	if (!m_notes.empty()) {
		return true;
	}
	if (!m_db.exec("INSERT INTO notes(title, body, updated) VALUES (?, ?, ?)",
				   {V::t(kWelcomeTitle), V::t(kWelcomeBody), V::i(nowUnix())})) {
		return false;
	}
	return reloadNotes();
}

bool SqliteApp::runSmoke() {
	if (!openDb()) {
		return false;
	}
	if (!m_db.exec("INSERT INTO notes(title, body, updated) VALUES (?, ?, ?)",
				   {V::t("smoke"), V::t("smoke body"), V::i(nowUnix())})) {
		return false;
	}
	const int id = static_cast<int>(m_db.lastInsertId());
	if (!reloadNotes()) {
		return false;
	}
	bool found = false;
	for (const auto& n : m_notes) {
		if (n.id == id && n.title == "smoke" && n.body == "smoke body") {
			found = true;
			break;
		}
	}
	if (!found) {
		return false;
	}
	if (!m_db.exec("UPDATE notes SET body=?, updated=? WHERE id=?",
				   {V::t("smoke updated"), V::i(nowUnix()), V::i(id)})) {
		return false;
	}
	if (!reloadNotes()) {
		return false;
	}
	found = false;
	for (const auto& n : m_notes) {
		if (n.id == id && n.body == "smoke updated") {
			found = true;
			break;
		}
	}
	if (!found) {
		return false;
	}
	if (!m_db.exec("DELETE FROM notes WHERE id=?", {V::i(id)})) {
		return false;
	}
	if (!reloadNotes()) {
		return false;
	}
	for (const auto& n : m_notes) {
		if (n.id == id) {
			return false;
		}
	}
	return true;
}

void SqliteApp::setupUi() {
	auto* ui = getEngine()->getUiManager();
	if (!ui) {
		spdlog::warn("sqlite: no IMui - rigImGui failed to attach");
		return;
	}
	auto* mui = dynamic_cast<rigkit::Mui*>(ui);
	if (mui) {
		mui->addAllHostPanels();
	}
	auto* wm = mui ? mui->getWindowManager() : nullptr;
	if (!wm) {
		return;
	}
	wm->createWindow<NotesWindow>(this);
	wm->showWindow("Notes");
	if (!mui) {
		return;
	}
	mui->setDockLayoutBuilder([mui](ImGuiID dockspaceId) {
		ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspaceId);
		if (!node) {
			return;
		}
		if (node->IsSplitNode()) {
			mui->setDockLayoutBuilder(nullptr);
			return;
		}

		const ImGuiViewport* vp = ImGui::GetMainViewport();
		ImGui::DockBuilderRemoveNode(dockspaceId);
		ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspaceId, vp->WorkSize);

		ImGuiID left = 0;
		ImGuiID center = 0;
		ImGuiID right = 0;
		ImGuiID bottom = 0;
		ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Left, 0.22f, &left, &center);
		ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.28f, &right, &center);
		ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.22f, &bottom, &center);

		ImGui::DockBuilderDockWindow("Scene", left);
		ImGui::DockBuilderDockWindow("Layers", left);
		ImGui::DockBuilderDockWindow("Windows", left);
		ImGui::DockBuilderDockWindow("Properties", right);
		ImGui::DockBuilderDockWindow("Notes", center);
		ImGui::DockBuilderDockWindow("Log", bottom);
		ImGui::DockBuilderFinish(dockspaceId);
		mui->setDockLayoutBuilder(nullptr);
	});
}

void SqliteApp::setup() {
	spdlog::info("sqlite setup");
	m_engine->setClearColor(0.12f, 0.14f, 0.18f, 1.0f);
	bootstrapPacks();

	if (m_smoke) {
		const bool ok = runSmoke();
		if (!ok) {
			spdlog::error("sqlite --smoke-sqlite failed: {}", m_db.lastError());
		} else {
			spdlog::info("sqlite --smoke-sqlite OK");
		}
		if (auto* win = getEngine()->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
		if (!ok) {
			std::exit(1);
		}
		return;
	}

	if (!openDb()) {
		spdlog::error("sqlite: database unavailable");
	} else if (!seedIfEmpty()) {
		spdlog::error("sqlite: seed failed: {}", m_db.lastError());
	} else if (!m_notes.empty()) {
		selectNote(m_notes.front().id);
	}
	setupUi();
}

void SqliteApp::exit() {
	if (m_dirty) {
		saveSelected();
	}
	m_db.close();
	spdlog::info("sqlite exit");
}
