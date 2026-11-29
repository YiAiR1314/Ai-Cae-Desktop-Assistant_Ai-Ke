#pragma once
#include <QWidget>
#include <QTimer>
#include <QLineEdit>
#include <QTextEdit>
#include <QDialog>
#include <QFormLayout>
#include <QSettings>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QComboBox>

// 交互对话框类
class ChatDialog : public QWidget {
    Q_OBJECT
public:
    ChatDialog(QWidget *parent = nullptr);
    void appendMessage(const QString &msg, bool isUser);

private:
    QTextEdit *chatHistory; // 显示聊天记录
    QLineEdit *inputBox;    // 输入框
    QWidget *dialogWidget;  // 背景容器
	QNetworkAccessManager *networkManager; // 网络管理器
    void sendToAI(const QString &userMessage); // 发送给AI的函数
	ChatDialog *chatDialog;
    QTimer *hideTimer;
    QPoint dragPosition;
    void updateChatDialogPosition(); // 用来动态计算聊天框位置
};

// AI珂本体
class PetWindow : public QWidget {
    Q_OBJECT
public:
    PetWindow(QWidget *parent = nullptr);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override; // 右键菜单

private:
    ChatDialog *chatDialog;
    QTimer *hideTimer;
    QPoint dragPosition;
    void updateChatDialogPosition();
};

// 设置对话框类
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
    // 辅助函数
    void loadConfigToUI(const QString &configName);
    void handleRenameConfig(const QString &oldName, const QString &newName);
};