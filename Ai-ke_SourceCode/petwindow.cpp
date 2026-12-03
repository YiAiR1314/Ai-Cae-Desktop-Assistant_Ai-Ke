#include "petwindow.h"
#include "crypto.h"
#include <QScreen>
#include <QFile>
#include <QCoreApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTimer>
#include <QMouseEvent>
#include <QFormLayout>
#include <QContextMenuEvent>
#include <QGraphicsDropShadowEffect>
#include <QScrollBar>
#include <QRegularExpression>
#include <QMenu>
#include <QGuiApplication>
#include <QApplication>
#include <QDebug>
#include <QStandardPaths>
#include <QInputDialog>
#include <QMessageBox>
#include <QPainter>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>

// ================= TransparentLabel 的实现 =================
void TransparentLabel::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    if (pixmap().isNull()) return;

    QPainter painter(this);
    painter.setOpacity(opacityValue);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QSize labelSize = this->size();
    QSize targetSize = labelSize * 1.2; 
    QPixmap scaledPixmap = pixmap().scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    
    int x = (labelSize.width() - scaledPixmap.width()) / 2;
    int y = (labelSize.height() - scaledPixmap.height()) / 2;

    painter.drawPixmap(x, y, scaledPixmap);
}

// ================= ChatDialog 的实现 =================
ChatDialog::ChatDialog(QWidget *parent) : QWidget(parent) {
    networkManager = new QNetworkAccessManager(this);
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);

    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenRect = screen->availableGeometry();
    int dialogWidth = screenRect.width() / 4;  
    int dialogHeight = screenRect.height() / 2; 
    if (dialogWidth < 300) dialogWidth = 300;
    if (dialogHeight < 400) dialogHeight = 400;
    
    int shadowMargin = 15;
    setFixedSize(dialogWidth + shadowMargin * 2, dialogHeight + shadowMargin * 2);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(shadowMargin, shadowMargin, shadowMargin, shadowMargin);

    QWidget *whiteBox = new QWidget(this);
    whiteBox->setStyleSheet("background-color: #ffffff; border-radius: 10px;"); 
    mainLayout->addWidget(whiteBox);

    // 背景图片
    TransparentLabel *bgImageLabel = new TransparentLabel(whiteBox); 
    QString imagePath = QString(PROJECT_SOURCE_DIR) + "/images/ai-ke_GirdGirl.png";
    QPixmap bgPixmap(imagePath);
    
    if (!bgPixmap.isNull()) {
        bgImageLabel->setPixmap(bgPixmap);
        bgImageLabel->opacityValue = 0.3;
        bgImageLabel->setGeometry(0, 0, dialogWidth, dialogHeight);
        bgImageLabel->setAlignment(Qt::AlignCenter);
    } else {
        qDebug() << "❌ 背景图片没加载出来，检查路径！";
    }
    bgImageLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    bgImageLabel->lower(); 

    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);               
    shadow->setColor(QColor(0, 0, 0, 80));   
    shadow->setOffset(0, 4);                 
    whiteBox->setGraphicsEffect(shadow);     

    QVBoxLayout *innerLayout = new QVBoxLayout(whiteBox);
    innerLayout->setContentsMargins(15, 15, 15, 15);
    
    chatHistory = new QTextEdit(whiteBox);
    chatHistory->setStyleSheet("border: none; background-color: transparent; font-size: 13px;"); 
    chatHistory->setReadOnly(true);
    innerLayout->addWidget(chatHistory);

    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputBox = new QLineEdit(whiteBox);
    inputBox->setPlaceholderText("跟我聊点什么吧...");
    inputBox->setStyleSheet("border: 1px solid #ccc; border-radius: 15px; padding: 5px 10px; background-color: rgba(255, 255, 255, 200);");
    inputBox->setMinimumHeight(30);
    
    QPushButton *sendBtn = new QPushButton("发送", whiteBox);
    sendBtn->setStyleSheet("background-color: #8f91d7; color: white; border-radius: 15px; padding: 5px 15px;");
    sendBtn->setMinimumHeight(30);
    
    inputLayout->addWidget(inputBox);
    inputLayout->addWidget(sendBtn);
    innerLayout->addLayout(inputLayout);

    connect(sendBtn, &QPushButton::clicked, this, [this]() {
        QString text = inputBox->text().trimmed();
        if (!text.isEmpty()) {
            appendMessage(text, true);
            inputBox->clear();
            appendMessage("思考中...咕叽咕叽...", false); 
            sendToAI(text); 
        }
    });
    connect(inputBox, &QLineEdit::returnPressed, sendBtn, &QPushButton::click);
}

void ChatDialog::enterEvent(QEnterEvent *event) {
    Q_UNUSED(event);
}

void ChatDialog::leaveEvent(QEvent *event) {
    Q_UNUSED(event);
}

void ChatDialog::appendMessage(const QString &msg, bool isUser) {
    QString nameColor = isUser ? "#c5ad24" : "#8f91d7"; 
    QString name = isUser ? "仿真狂人" : "珂";
    
    if (isUser) {
        QString safeMsg = msg.toHtmlEscaped(); 
        safeMsg.replace("\n", "<br>");
        chatHistory->append(QString("<span style='color:%1; font-weight:bold;'>%2:</span><br><span style='color:black;'>%3</span><br>")
                            .arg(nameColor, name, safeMsg));
        return;
    }

    QString htmlMsg = msg.toHtmlEscaped(); 
    htmlMsg.replace(QRegularExpression("\\*\\*(.*?)\\*\\*"), "<b>\\1</b>");
    htmlMsg.replace(QRegularExpression("`(.*?)`"), "<code style='background-color:#eee; padding:2px; border-radius:3px;'>\\1</code>");
    htmlMsg.replace(QRegularExpression("```(.*?)```"), "<pre style='background-color:#f4f4f4; padding:5px; border-radius:5px; font-size:11px;'>\\1</pre>");
    htmlMsg.replace("\n", "<br>");

    chatHistory->append(QString("<span style='color:%1; font-weight:bold;'>%2:</span><br><span style='color:#333;'>%3</span><br>")
                        .arg(nameColor, name, htmlMsg));
    chatHistory->verticalScrollBar()->setValue(chatHistory->verticalScrollBar()->maximum());
}

void ChatDialog::sendToAI(const QString &userMessage) {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    QString currentConfig = settings.value("CurrentConfig").toString();
    
    if (currentConfig.isEmpty()) {
        appendMessage("请先在右键菜单里设置 AI 接口！", false);
        return;
    }

    settings.beginGroup(currentConfig);
    QString encryptedKey = settings.value("apiKey").toString();
    QString apiKey = decryptString(encryptedKey); 
    QString apiUrl = settings.value("apiUrl", "https://api.deepseek.com/chat/completions").toString();
    QString modelName = settings.value("modelName", "deepseek-chat").toString();
    QString systemPrompt = settings.value("systemPrompt", "你是一个可爱的桌面助手。").toString();
    settings.endGroup();

    if (apiKey.isEmpty()) {
        appendMessage("请先在右键菜单里设置你的 API Key 哦！", false);
        return;
    }

    QUrl url(apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + apiKey).toUtf8());

    QJsonArray messagesArray;
    if (!systemPrompt.trimmed().isEmpty()) {
        QJsonObject sysObj;
        sysObj["role"] = "system";
        sysObj["content"] = systemPrompt;
        messagesArray.append(sysObj);
    }

    QJsonObject messageObj;
    messageObj["role"] = "user";
    messageObj["content"] = userMessage;
    messagesArray.append(messageObj);

    QJsonObject json;
    json["model"] = modelName;
    json["messages"] = messagesArray;
    json["temperature"] = 0.7;

    QJsonDocument doc(json);
    QByteArray postData = doc.toJson();

    QNetworkReply *reply = networkManager->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray responseData = reply->readAll();
            QJsonDocument responseDoc = QJsonDocument::fromJson(responseData);
            QJsonObject responseObj = responseDoc.object();
            QJsonArray choices = responseObj["choices"].toArray();
            if (!choices.isEmpty()) {
                QJsonObject firstChoice = choices[0].toObject();
                QJsonObject message = firstChoice["message"].toObject();
                QString aiText = message["content"].toString();
                appendMessage(aiText, false);
            }
        } else {
            appendMessage("网络好像断开了... " + reply->errorString(), false);
        }
        reply->deleteLater();
    });
}

// ================= PetWindow 的实现 =================
PetWindow::PetWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground); 
    setFixedSize(120, 120);
    
    QLabel *bgLabel = new QLabel(this);
    bgLabel->setFixedSize(120, 120);
    
    QString imagePath = QString(PROJECT_SOURCE_DIR) + "/images/ai-ke_GirdGirl.png";
    QPixmap pixmap(imagePath);
    if (!pixmap.isNull()) {
        bgLabel->setPixmap(pixmap.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        bgLabel->setStyleSheet("background-color: orange; border-radius: 60px;"); // 兜底
    }
    bgLabel->move(0, 0);
    bgLabel->setStyleSheet("background: transparent;");
    bgLabel->setAttribute(Qt::WA_TransparentForMouseEvents); 

    chatDialog = new ChatDialog();
    chatDialog->hide();
    chatDialog->appendMessage("你好！我是AI-CAE桌面娘，珂～", false);

    hideTimer = new QTimer(this);
    hideTimer->setInterval(100); // 每 100 毫秒检查一次
    connect(hideTimer, &QTimer::timeout, this, [this]() {
        // 如果聊天框正在显示
        if (chatDialog->isVisible()) {
            // 获取鼠标当前的全局位置
            QPoint cursorPos = QCursor::pos();
            
            bool onPet = rect().contains(mapFromGlobal(cursorPos));
            
            // 判断鼠标是否在聊天框身上（加上聊天框四周的阴影边距 15 像素容错）
            QRect chatRect = chatDialog->geometry();
            // 因为 chatDialog 是独立窗口，需要把全局坐标转换一下
            bool onChat = chatDialog->rect().contains(chatDialog->mapFromGlobal(cursorPos));

            if (!onPet && !onChat) {
                chatDialog->hide();
            }
        }
    });
}

void PetWindow::enterEvent(QEnterEvent *event) {
    Q_UNUSED(event);
    hideTimer->stop(); 
    updateChatDialogPosition(); 
    chatDialog->show();
    hideTimer->start();
}

void PetWindow::leaveEvent(QEvent *event) {
    Q_UNUSED(event);
}

void PetWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void PetWindow::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        QPoint newPos = event->globalPosition().toPoint() - dragPosition;
        QScreen *screen = QGuiApplication::screenAt(event->globalPosition().toPoint());
        if (screen) {
            QRect screenRect = screen->availableGeometry();
            if (newPos.x() < screenRect.left()) newPos.setX(screenRect.left());
            if (newPos.y() < screenRect.top()) newPos.setY(screenRect.top());
            if (newPos.x() + width() > screenRect.right()) newPos.setX(screenRect.right() - width());
            if (newPos.y() + height() > screenRect.bottom()) newPos.setY(screenRect.bottom() - height());
        }
        move(newPos);
        if (chatDialog->isVisible()) {
            updateChatDialogPosition(); 
        }
        event->accept();
    }
}

void PetWindow::contextMenuEvent(QContextMenuEvent *event) {
    QMenu menu(this);
    QAction *settingsAction = menu.addAction("设置 AI接口");
    QAction *quitAction = menu.addAction("关闭 AI桌面助手");
    menu.setStyleSheet("QMenu { background-color: white; border: 1px solid #ccc; }"
                       "QMenu::item { padding: 5px 20px; color: black; }"
                       "QMenu::item:selected { background-color: #ff8c00; color: white; }");

    QAction *selectedAction = menu.exec(event->globalPos());
    if (selectedAction == settingsAction) {
        SettingsDialog *dialog = new SettingsDialog(nullptr); 
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
    } else if (selectedAction == quitAction) {
        QApplication::quit();
    }
}

void PetWindow::updateChatDialogPosition() {
    QScreen *screen = QGuiApplication::screenAt(this->pos());
    if (!screen) screen = QGuiApplication::primaryScreen();
    QRect screenRect = screen->availableGeometry();
    QPoint globalPos = mapToGlobal(QPoint(0, 0));
    
    int dialogW = chatDialog->width();
    int dialogH = chatDialog->height();
    int shadowMargin = 15; 

    int targetX = globalPos.x() + width() / 2 - dialogW / 2 + shadowMargin;
    int targetY = globalPos.y() - dialogH + shadowMargin;

    if (targetX - shadowMargin < screenRect.left()) {
        targetX = screenRect.left() + shadowMargin;
    } else if (targetX + dialogW - shadowMargin > screenRect.right()) {
        targetX = screenRect.right() - dialogW + shadowMargin;
    }

    if (targetY < screenRect.top()) {
        targetY = globalPos.y() + height() - shadowMargin; 
    }
    chatDialog->move(targetX, targetY);
}

// ================= SettingsDialog 的实现 =================
SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent) {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    settings = new QSettings(configPath, QSettings::IniFormat, this);

    setWindowTitle("AI 接口设置");
    setFixedSize(450, 400);
    setStyleSheet("QDialog { background-color: #f9f9f9; } "
                  "QLineEdit, QTextEdit, QComboBox { border: 1px solid #ccc; border-radius: 5px; padding: 5px; } "
                  "QPushButton { background-color: #ff8c00; color: white; border-radius: 5px; padding: 5px 15px; font-weight: bold; }");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    QHBoxLayout *topLayout = new QHBoxLayout();
    configComboBox = new QComboBox(this);
    configComboBox->setEditable(true); 
    configComboBox->setStyleSheet("QComboBox { border: 1px solid #ff8c00; padding: 2px; } QComboBox::drop-down { border: none; }");

    QPushButton *addNewBtn = new QPushButton("新增配置", this);
    addNewBtn->setStyleSheet("background-color: #4CAF50;");
    
    topLayout->addWidget(new QLabel("选择配置:"));
    topLayout->addWidget(configComboBox, 1);
    topLayout->addWidget(addNewBtn);
    mainLayout->addLayout(topLayout);

    QFormLayout *formLayout = new QFormLayout();
    apiKeyEdit = new QLineEdit(this);
    apiKeyEdit->setEchoMode(QLineEdit::Password); 
    apiUrlEdit = new QLineEdit(this);
    modelEdit = new QLineEdit(this);
    promptEdit = new QTextEdit(this);
    promptEdit->setFixedHeight(60);

    formLayout->addRow("API Key:", apiKeyEdit);
    formLayout->addRow("API URL:", apiUrlEdit);
    formLayout->addRow("模型名称:", modelEdit);
    formLayout->addRow("角色设定:", promptEdit);
    mainLayout->addLayout(formLayout);

    QPushButton *saveBtn = new QPushButton("保存并应用", this);
    mainLayout->addWidget(saveBtn);

    connect(configComboBox, &QComboBox::currentTextChanged, this, [this](const QString &text) {
        if (!text.isEmpty() && text != "新建配置...") {
            loadConfigToUI(text);
        }
    });

    connect(configComboBox->lineEdit(), &QLineEdit::editingFinished, this, [this]() {
        static QString lastValidName = configComboBox->itemText(0); 
        QString newName = configComboBox->currentText().trimmed();
        if (newName.isEmpty()) {
            configComboBox->setCurrentText(lastValidName); 
            return;
        }
        if (newName == lastValidName) return;
        if (settings->childGroups().contains(newName)) {
            QMessageBox::warning(this, "错误", "该配置名已存在，请换一个！");
            configComboBox->setCurrentText(lastValidName);
            return;
        }
        handleRenameConfig(lastValidName, newName);
        lastValidName = newName; 
    });

    connect(addNewBtn, &QPushButton::clicked, this, [this]() {
        bool ok;
        QString newName = QInputDialog::getText(this, "新增配置", "请输入新配置的名称:", QLineEdit::Normal, "", &ok);
        if (ok && !newName.trimmed().isEmpty()) {
            newName = newName.trimmed();
            if (settings->childGroups().contains(newName)) {
                QMessageBox::warning(this, "错误", "该配置名已存在，请换一个！");
                return;
            }
            configComboBox->addItem(newName);
            configComboBox->setCurrentText(newName);
            apiKeyEdit->clear();
            apiUrlEdit->setText("https://api.deepseek.com/chat/completions");
            modelEdit->setText("deepseek-chat");
            promptEdit->setText("你是一个可爱的桌面助手，叫珂。");
            apiKeyEdit->setFocus();
        }
    });

    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        saveCurrentConfig();
        accept(); 
    });

    loadConfigList();
    QString currentConf = configComboBox->currentText();
    if (!currentConf.isEmpty()) {
        loadConfigToUI(currentConf);
    }
}

void SettingsDialog::loadConfigList() {
    configComboBox->blockSignals(true);
    configComboBox->clear();
    QStringList groups = settings->childGroups();
    
    if (groups.isEmpty()) {
        configComboBox->addItem("默认配置");
        settings->setValue("CurrentConfig", "默认配置");
        settings->beginGroup("默认配置");
        settings->setValue("apiUrl", "https://api.deepseek.com/chat/completions");
        settings->setValue("modelName", "deepseek-chat");
        settings->setValue("systemPrompt", "你是一个可爱的桌面助手，叫珂。回复要简短、傲娇、可爱。");
        settings->endGroup();
        settings->sync();
    } else {
        configComboBox->addItems(groups);
        QString currentConfig = settings->value("CurrentConfig", groups.first()).toString();
        configComboBox->setCurrentText(currentConfig);
    }
    configComboBox->blockSignals(false);
}

void SettingsDialog::loadConfigToUI(const QString &configName) {
    settings->beginGroup(configName);
    QString encKey = settings->value("apiKey", "").toString();
    apiKeyEdit->setText(encKey.isEmpty() ? "" : decryptString(encKey));
    apiUrlEdit->setText(settings->value("apiUrl", "").toString());
    modelEdit->setText(settings->value("modelName", "").toString());
    promptEdit->setText(settings->value("systemPrompt", "").toString());
    settings->endGroup();
}

void SettingsDialog::saveCurrentConfig() {
    QString configName = configComboBox->currentText();
    if (configName.isEmpty()) return;

    settings->beginGroup(configName);
    settings->setValue("apiKey", encryptString(apiKeyEdit->text()));
    settings->setValue("apiUrl", apiUrlEdit->text());
    settings->setValue("modelName", modelEdit->text());
    settings->setValue("systemPrompt", promptEdit->toPlainText());
    settings->endGroup();

    settings->setValue("CurrentConfig", configName);
    settings->sync();
}

void SettingsDialog::handleRenameConfig(const QString &oldName, const QString &newName) {
    if (oldName.isEmpty() || oldName == newName) return;

    settings->beginGroup(oldName);
    QString encKey = settings->value("apiKey").toString();
    QString url = settings->value("apiUrl").toString();
    QString model = settings->value("modelName").toString();
    QString prompt = settings->value("systemPrompt").toString();
    settings->endGroup();

    settings->beginGroup(newName);
    settings->setValue("apiKey", encKey);
    settings->setValue("apiUrl", url);
    settings->setValue("modelName", model);
    settings->setValue("systemPrompt", prompt);
    settings->endGroup();

    if (settings->value("CurrentConfig").toString() == oldName) {
        settings->setValue("CurrentConfig", newName);
    }

    settings->remove(oldName);
    settings->sync();

    configComboBox->blockSignals(true);
    configComboBox->clear();
    configComboBox->addItems(settings->childGroups());
    configComboBox->setCurrentText(newName);
    configComboBox->blockSignals(false);
}