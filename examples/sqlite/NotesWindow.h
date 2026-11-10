#pragma once

#include <string>
#include "packs/rigImGui/src/ImGuiPanel.h"

class SqliteApp;

class NotesWindow : public rigkit::ImGuiPanel {
  public:
	explicit NotesWindow(SqliteApp* app);

  protected:
	void renderContents() override;

  private:
	void drawList();
	void drawEditor();

	SqliteApp* m_app = nullptr;
	std::string m_filter;
};
