#pragma once

#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QPlainTextEdit;

namespace fincept::screens {

/// Research-first landing screen that unifies the existing Fincept research modules.
/// It routes users into the native company, macro, geopolitical, maritime, news and
/// source screens. AI prompts are handed to AI Chat as drafts; this screen never
/// submits a model request itself.
class ResearchWorkspaceScreen : public QWidget {
    Q_OBJECT
  public:
    explicit ResearchWorkspaceScreen(QWidget* parent = nullptr);

  private:
    void refresh_theme();
    void open_route(const QString& screen_id, const QString& section = {}, const QString& focus = {});
    void open_company();
    void open_country();
    void draft_in_ai_chat();
    void set_example_prompt(const QString& prompt);

    QLineEdit* company_edit_ = nullptr;
    QLineEdit* country_edit_ = nullptr;
    QPlainTextEdit* prompt_edit_ = nullptr;
};

} // namespace fincept::screens
