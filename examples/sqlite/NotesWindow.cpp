#include "NotesWindow.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <imgui.h>
#include "app.h"

namespace {

int inputTextResizeCallback(ImGuiInputTextCallbackData* data) {
	if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
		auto* str = static_cast<std::string*>(data->UserData);
		str->resize(static_cast<size_t>(data->BufTextLen));
		data->Buf = str->data();
	}
	return 0;
}

bool inputTextString(const char* label, std::string& str, ImGuiInputTextFlags flags = 0) {
	if (str.capacity() <= str.size()) {
		str.reserve(str.size() + 64);
	}
	return ImGui::InputText(label, str.data(), str.capacity() + 1,
							flags | ImGuiInputTextFlags_CallbackResize, inputTextResizeCallback,
							&str);
}

bool inputTextMultilineString(const char* label, std::string& str, const ImVec2& size) {
	if (str.capacity() <= str.size()) {
		str.reserve(str.size() + 256);
	}
	return ImGui::InputTextMultiline(label, str.data(), str.capacity() + 1, size,
									 ImGuiInputTextFlags_CallbackResize, inputTextResizeCallback,
									 &str);
}

bool containsI(const std::string& hay, const std::string& needle) {
	if (needle.empty()) {
		return true;
	}
	return std::search(hay.begin(), hay.end(), needle.begin(), needle.end(),
					   [](char a, char b) {
						   return std::tolower(static_cast<unsigned char>(a)) ==
								  std::tolower(static_cast<unsigned char>(b));
					   }) != hay.end();
}

void firstLine(const std::string& text, char* out, size_t outSize) {
	size_t n = 0;
	while (n + 1 < outSize && n < text.size() && text[n] != '\n' && text[n] != '\r') {
		out[n] = text[n];
		++n;
	}
	out[n] = '\0';
	if (out[0] == '\0') {
		std::snprintf(out, outSize, "Untitled");
	}
}

const char* listLabel(const std::string& titleText, const std::string& bodyText,
					  std::int64_t updated, char* buf, size_t bufSize) {
	char title[160];
	if (!titleText.empty()) {
		firstLine(titleText, title, sizeof(title));
	} else {
		firstLine(bodyText, title, sizeof(title));
	}
	if (updated <= 0) {
		std::snprintf(buf, bufSize, "%s", title);
		return buf;
	}
	const auto now = std::time(nullptr);
	const auto dt = now - static_cast<std::time_t>(updated);
	char age[16];
	if (dt < 60) {
		std::snprintf(age, sizeof(age), "now");
	} else if (dt < 3600) {
		std::snprintf(age, sizeof(age), "%dm", static_cast<int>(dt / 60));
	} else if (dt < 86400) {
		std::snprintf(age, sizeof(age), "%dh", static_cast<int>(dt / 3600));
	} else {
		std::snprintf(age, sizeof(age), "%dd", static_cast<int>(dt / 86400));
	}
	std::snprintf(buf, bufSize, "%s  %s", title, age);
	return buf;
}

} // namespace

NotesWindow::NotesWindow(SqliteApp* app) : rigkit::ImGuiPanel("Notes", 0), m_app(app) {}

void NotesWindow::renderContents() {
	if (!m_app) {
		return;
	}

	ImVec2 tableSize = ImGui::GetContentRegionAvail();
	if (!m_app->dbError().empty()) {
		tableSize.y -= ImGui::GetTextLineHeightWithSpacing();
	}
	if (ImGui::BeginTable("notes_split", 2,
						  ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, tableSize)) {
		ImGui::TableSetupColumn("list", ImGuiTableColumnFlags_WidthFixed, 240.f);
		ImGui::TableSetupColumn("editor", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableNextColumn();
		drawList();
		ImGui::TableNextColumn();
		drawEditor();
		ImGui::EndTable();
	}

	if (!m_app->dbError().empty()) {
		ImGui::TextColored(ImVec4(1.f, 0.4f, 0.3f, 1.f), "%s", m_app->dbError().c_str());
	}
}

void NotesWindow::drawList() {
	if (ImGui::Button("New")) {
		m_app->newNote();
	}
	ImGui::SameLine();
	ImGui::SetNextItemWidth(-FLT_MIN);
	inputTextString("##filter", m_filter, ImGuiInputTextFlags_EscapeClearsAll);

	ImGui::Separator();
	if (!ImGui::BeginChild("notes_list", ImVec2(0, 0), ImGuiChildFlags_None)) {
		ImGui::EndChild();
		return;
	}

	char label[256];
	for (const auto& note : m_app->notes()) {
		if (!containsI(note.title, m_filter) && !containsI(note.body, m_filter)) {
			continue;
		}
		const bool selected = note.id == m_app->selectedId();
		const std::string& title = selected ? m_app->draftTitle() : note.title;
		const std::string& body = selected ? m_app->draftBody() : note.body;
		ImGui::PushID(note.id);
		if (ImGui::Selectable(listLabel(title, body, note.updated, label, sizeof(label)), selected)) {
			m_app->selectNote(note.id);
		}
		ImGui::PopID();
	}
	ImGui::EndChild();
}

void NotesWindow::drawEditor() {
	if (m_app->selectedId() == 0) {
		ImGui::TextDisabled("Select a note, or click New.");
		return;
	}

	ImGui::PushID(m_app->selectedId());
	if (ImGui::Button("Save") || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false))) {
		m_app->saveSelected();
	}
	ImGui::SameLine();
	if (ImGui::Button("Delete")) {
		m_app->deleteSelected();
		ImGui::PopID();
		return;
	}
	if (m_app->dirty()) {
		ImGui::SameLine();
		ImGui::TextUnformatted("unsaved");
	}

	ImGui::SetNextItemWidth(-FLT_MIN);
	if (inputTextString("##title", m_app->draftTitle())) {
		m_app->markDirty();
	}

	const ImVec2 bodySize = ImVec2(-FLT_MIN, -FLT_MIN);
	if (inputTextMultilineString("##body", m_app->draftBody(), bodySize)) {
		m_app->markDirty();
	}
	ImGui::PopID();
}
