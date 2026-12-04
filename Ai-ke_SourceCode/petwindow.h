#pragma once
#include <QWidget>
#include <QDialog>
#include <QTimer>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QPoint>
#include <QLabel>
#include <QListWidget>
#include <QTextCursor>

// ================= 自定义透明 QLabel =================
class TransparentLabel : public QLabel {
public:
    qreal opacityValue = 1.0; 
    TransparentLabel(QWidget *parent = nullptr) : QLabel(parent) {}
protected:
    void paintEvent(QPaintEvent *event) override;
};

// ================= 聊天对话框 =================
class ChatDialog : public QWidget {
    Q_OBJECT
public:
    ChatDialog(QWidget *parent = nullptr);
    void appendMessage(const QString &msg, bool isUser);
	void updateTheme();
	void reloadAvatar();

private:
    QListWidget *chatHistory;
    QLineEdit *inputBox;
    QNetworkAccessManager *networkManager;
	QWidget *whiteBox;
    QPushButton *sendBtn;
    TransparentLabel *bgImageLabel;
	QTextCursor currentReplyCursor; // 🌟 用于流式输出的光标
	QString streamBuffer; // 🌟 用于处理流式接收时的残包
	QString currentAiRawText; // 🌟 用来记录当前AI流式输出累积的纯文本
	QString fullChatLogHtml; // 🌟 记录除当前 AI 回复外的所有历史 HTML
	void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void sendToAI(const QString &userMessage);
};

// ================= 桌面助手 =================
class PetWindow : public QWidget {
    Q_OBJECT
public:
    PetWindow(QWidget *parent = nullptr);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    ChatDialog *chatDialog;
    QTimer *hideTimer;
    QPoint dragPosition;
    void updateChatDialogPosition();
};

// ================= 设置对话框 =================
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(QWidget *parent = nullptr);
    void loadConfigList();
    void saveCurrentConfig();

private:
    QComboBox *configComboBox;
    QLineEdit *apiKeyEdit;
    QLineEdit *apiUrlEdit;
    QLineEdit *modelEdit;       
    QTextEdit *promptEdit; 
    QSettings *settings;
    
    void loadConfigToUI(const QString &configName);
    void handleRenameConfig(const QString &oldName, const QString &newName);
};