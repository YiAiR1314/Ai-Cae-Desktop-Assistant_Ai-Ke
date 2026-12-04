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
#include <QFileDialog>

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

    whiteBox = new QWidget(this);
    whiteBox->setStyleSheet("background-color: #ffffff; border-radius: 10px;"); 
    mainLayout->addWidget(whiteBox);

    // 背景图片
    bgImageLabel = new TransparentLabel(whiteBox); 
    QPixmap bgPixmap(":/images/ai-ke_GirdGirl.png");
    if (!bgPixmap.isNull()) {
        bgImageLabel->setPixmap(bgPixmap);
        bgImageLabel->setGeometry(0, 0, dialogWidth, dialogHeight);
        bgImageLabel->setAlignment(Qt::AlignCenter);
    }
    bgImageLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    bgImageLabel->setStyleSheet("background: transparent;");
    bgImageLabel->lower(); 

    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);               
    shadow->setColor(QColor(0, 0, 0, 80));   
    shadow->setOffset(0, 4);                 
    whiteBox->setGraphicsEffect(shadow);     

    QVBoxLayout *innerLayout = new QVBoxLayout(whiteBox);
    innerLayout->setContentsMargins(15, 15, 15, 15);
    
    // 🌟 使用 QListWidget 完美替代 QTextEdit
    chatHistory = new QListWidget(whiteBox);
    chatHistory->setStyleSheet("border: none; background-color: transparent;");
    chatHistory->setSelectionMode(QAbstractItemView::NoSelection);
    chatHistory->setFocusPolicy(Qt::NoFocus);
    chatHistory->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel); // 平滑滚动
    chatHistory->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // 禁用横向滚动条
    innerLayout->addWidget(chatHistory);

    // 底部输入区
    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputBox = new QLineEdit(whiteBox);
    inputBox->setPlaceholderText("跟我聊点什么吧...");
    inputBox->setMinimumHeight(35);
    
    sendBtn = new QPushButton("发送", whiteBox);
    sendBtn->setMinimumHeight(35);
    
    inputLayout->addWidget(inputBox);
    inputLayout->addWidget(sendBtn);
    innerLayout->addLayout(inputLayout);

    connect(sendBtn, &QPushButton::clicked, this, [this]() {
        QString text = inputBox->text().trimmed();
        if (!text.isEmpty()) {
            inputBox->clear();
            sendToAI(text); 
        }
    });
    connect(inputBox, &QLineEdit::returnPressed, sendBtn, &QPushButton::click);
    
    reloadAvatar(); // 初始化加载头像
    updateTheme(); 
}

void ChatDialog::enterEvent(QEnterEvent *event) { Q_UNUSED(event); }

void ChatDialog::leaveEvent(QEvent *event) { Q_UNUSED(event); }

void ChatDialog::appendMessage(const QString &msg, bool isUser) {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    bool isDark = settings.value("Theme/DarkMode", false).toBool();
    
    // 🎨 微信级高级配色
    QString nameColor = isUser ? (isDark ? "#c4b5fd" : "#7c3aed") : (isDark ? "#93c5fd" : "#2563eb");
    QString bubbleBg = isUser ? (isDark ? "#4c1d95" : "#ede9fe") : (isDark ? "#374151" : "#ffffff");
    QString textColor = isUser ? (isDark ? "#f3f4f6" : "#1f2937") : (isDark ? "#d1d5db" : "#374151");
    
    // 1. 自定义行控件
    QWidget *rowWidget = new QWidget();
    QHBoxLayout *rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(5, 5, 5, 5);
    rowLayout->setSpacing(10);
    
    // 2. 头像（目前用圆形占位，以后可以直接换成 QPixmap）
    QLabel *avatar = new QLabel();
    avatar->setFixedSize(36, 36);
    // 🌟 修改这里：如果开启了圆角，用 setStyleSheet；如果是本地图片，用 QPixmap
    if (isUser) {
        QString avatarPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/user_avatar.png";
        if (QFile::exists(avatarPath)) {
            QPixmap pix(avatarPath);
            avatar->setPixmap(pix.scaled(36, 36, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
            avatar->setStyleSheet("border-radius: 18px;"); // 切割成圆形
        } else {
            // 没有图片就用默认蓝色圆
            avatar->setStyleSheet(QString("background-color: %1; border-radius: 18px;").arg(nameColor));
        }
    } else {
        // 珂的头像（未来也可以改成读取本地图片）
        avatar->setStyleSheet(QString("background-color: %1; border-radius: 18px;").arg(nameColor));
    }

    // 3. 气泡
    QLabel *bubble = new QLabel(msg);
    bubble->setWordWrap(true); // 自动换行
    bubble->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bubble->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred); // 限制最大宽度
    // 气泡最大宽度限制，防止内容过长时撑爆窗口
    bubble->setMaximumWidth(this->width() * 0.8);
    bubble->setStyleSheet(QString(
        "background-color: %1; color: %2; padding: 12px 16px; border-radius: 12px; font-size: 13px; line-height: 1.4;"
    ).arg(bubbleBg, textColor));
    
    // 4. 布局组装：左侧珂，右侧用户
    // 🌟 2. 重新组装主布局：用 contentWidget 把名字和气泡包起来
    QWidget *contentWidget = new QWidget();
    QVBoxLayout *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(4);

    QLabel *nameLabel = new QLabel(isUser ? "你" : "珂");
    nameLabel->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: bold;").arg(nameColor));

    // 名字和气泡在内部对齐（靠左还是靠右）
    if (isUser) {
        contentLayout->addWidget(nameLabel, 0, Qt::AlignRight);
        contentLayout->addWidget(bubble, 0, Qt::AlignRight);
    } else {
        contentLayout->addWidget(nameLabel, 0, Qt::AlignLeft);
        contentLayout->addWidget(bubble, 0, Qt::AlignLeft);
    }

    rowLayout->setContentsMargins(5, 5, 5, 5);
    rowLayout->setSpacing(10);

    // 把头像、内容盒子、弹性空间组装到一起
    if (isUser) {
        rowLayout->addStretch(1);            // 左侧弹簧把内容推向右边
        rowLayout->addWidget(contentWidget); // 中间放名字和气泡的盒子
        rowLayout->addWidget(avatar);        // 右侧放头像
    } else {
        rowLayout->addWidget(avatar);        // 左侧放头像
        rowLayout->addWidget(contentWidget); // 中间放名字和气泡的盒子
        rowLayout->addStretch(1);            // 右侧弹簧把内容推向左边
    }
    
    // 5. 添加进列表
    QListWidgetItem *item = new QListWidgetItem(chatHistory);
    item->setSizeHint(rowWidget->sizeHint()); // 让Item高度自适应内容
    chatHistory->setItemWidget(item, rowWidget);
    
    // 滚动到底部
    chatHistory->scrollToBottom();
}

void ChatDialog::reloadAvatar() {
    // 因为头像是在每次 appendMessage 时动态生成的，所以只要重新渲染聊天记录即可
    // 由于咱们没有重绘整个聊天记录的机制，我们暂时可以不做操作，新消息会自动用新头像。
}

void ChatDialog::sendToAI(const QString &userMessage) {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    QString currentConfig = settings.value("CurrentConfig").toString();
    if (currentConfig.isEmpty()) { appendMessage("请先设置接口", false); return; }

    settings.beginGroup(currentConfig);
    QString apiKey = decryptString(settings.value("apiKey").toString()); 
    QString apiUrl = settings.value("apiUrl").toString();
    QString modelName = settings.value("modelName").toString();
    QString systemPrompt = settings.value("systemPrompt").toString();
    settings.endGroup();
    if (apiKey.isEmpty()) { appendMessage("请先设置Key", false); return; }

    // 1. 显示用户消息和“思考中”
    appendMessage(userMessage, true);
    appendMessage("正在思考中...咕叽咕叽...", false);

    // 2. 发起网络请求
    QUrl url(apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + apiKey).toUtf8());

    QJsonArray messagesArray;
    if (!systemPrompt.trimmed().isEmpty()) {
        QJsonObject sysObj; sysObj["role"] = "system"; sysObj["content"] = systemPrompt;
        messagesArray.append(sysObj);
    }
    QJsonObject messageObj; messageObj["role"] = "user"; messageObj["content"] = userMessage;
    messagesArray.append(messageObj);

    QJsonObject json;
    json["model"] = modelName;
    json["messages"] = messagesArray;

    QNetworkReply *reply = networkManager->post(request, QJsonDocument(json).toJson());

    // 3. 接收结果
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        // 🌟 核心：直接从列表中删掉最后一项（也就是那个“思考中”）
        if (chatHistory->count() > 0) {
            QListWidgetItem *lastItem = chatHistory->takeItem(chatHistory->count() - 1);
            delete lastItem;
        }

        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonArray choices = doc.object()["choices"].toArray();
            if (!choices.isEmpty()) {
                QString aiText = choices[0].toObject()["message"].toObject()["content"].toString();
                appendMessage(aiText, false); // 显示真实回复
            }
        } else {
            appendMessage("网络好像断开了... " + reply->errorString(), false);
        }
        reply->deleteLater();
    });
}

void ChatDialog::updateTheme() {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    bool isDark = settings.value("Theme/DarkMode", false).toBool();

    // 1. 修改白板背景色
    whiteBox->setStyleSheet(QString("background-color: %1; border-radius: 10px;").arg(isDark ? "#1e1e24" : "#ffffff"));

    // 2. 输入框样式
    QString inputBg = isDark ? "#2d2d35" : "#f3f4f6";               
    QString inputBorder = isDark ? "#4b5563" : "#d1d5db";           
    QString inputText = isDark ? "#e5e7eb" : "#111827";             
    inputBox->setStyleSheet(QString(
        "QLineEdit { border: 1px solid %1; border-radius: 15px; padding: 5px 10px; background-color: %2; color: %3; }"
    ).arg(inputBorder, inputBg, inputText));

    // 3. 发送按钮
    sendBtn->setStyleSheet("QPushButton { background-color: #8f91d7; color: white; border-radius: 15px; padding: 5px 15px; }");

    // 4. 背景图透明度
    bgImageLabel->opacityValue = isDark ? 0.08 : 0.25; 
    bgImageLabel->update(); 
    
    // 5. 重绘所有气泡以适配新主题（可选，但为了完美切换，这里暂不重绘历史气泡，新气泡会直接使用新主题色）
}

// ================= PetWindow 的实现 =================
PetWindow::PetWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground); 
    setFixedSize(120, 120);
    
    QLabel *bgLabel = new QLabel(this);
    bgLabel->setFixedSize(120, 120);
    
    QPixmap pixmap(":/images/ai-ke_GirdGirl.png");
    if (!pixmap.isNull()) {
        bgLabel->setPixmap(pixmap.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        bgLabel->setStyleSheet("background-color: orange; border-radius: 60px;");
    }
    bgLabel->move(0, 0);
    bgLabel->setStyleSheet("background: transparent;");
    bgLabel->setAttribute(Qt::WA_TransparentForMouseEvents); 

    chatDialog = new ChatDialog();
    chatDialog->hide();
    chatDialog->appendMessage("你好！我是AI-CAE桌面娘，珂～", false);

    hideTimer = new QTimer(this);
    hideTimer->setInterval(100);
    connect(hideTimer, &QTimer::timeout, this, [this]() {
        if (chatDialog->isVisible()) {
            QPoint cursorPos = QCursor::pos();
            bool onPet = rect().contains(mapFromGlobal(cursorPos));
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

void PetWindow::leaveEvent(QEvent *event) { Q_UNUSED(event); }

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
        if (chatDialog->isVisible()) updateChatDialogPosition();
        event->accept();
    }
}

void PetWindow::contextMenuEvent(QContextMenuEvent *event) {
    QMenu menu(this);
    QAction *settingsAction = menu.addAction("设置 AI接口");
    QAction *avatarAction = menu.addAction("更换我的头像");
	QAction *themeAction = menu.addAction("切换主题模式");
    QAction *quitAction = menu.addAction("关闭 AI桌面助手");
    menu.setStyleSheet("QMenu { background-color: white; border: 1px solid #ccc; } QMenu::item { padding: 5px 20px; color: black; } QMenu::item:selected { background-color: #ff8c00; color: white; }");

    QAction *selectedAction = menu.exec(event->globalPos());
    if (selectedAction == settingsAction) {
        SettingsDialog *dialog = new SettingsDialog(nullptr); 
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
    } else if (selectedAction == avatarAction) { // 🌟 处理更换头像
        QString fileName = QFileDialog::getOpenFileName(this, "选择头像图片", "", "Images (*.png *.jpg *.jpeg)");
        if (!fileName.isEmpty()) {
            // 将用户选择的图片复制到程序数据目录，命名为 user_avatar.png
            QString destPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/user_avatar.png";
            if (QFile::exists(destPath)) {
                QFile::remove(destPath); // 如果旧头像存在，先删除
            }
            QFile::copy(fileName, destPath);
            
            // 提示用户
            QMessageBox::information(this, "成功", "头像更换成功！下一次发消息时生效。");
        }
    } else if (selectedAction == themeAction) {
        QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
        QSettings settings(configPath, QSettings::IniFormat);
        bool isDark = settings.value("Theme/DarkMode", false).toBool();
        settings.setValue("Theme/DarkMode", !isDark);
        settings.sync();
        chatDialog->updateTheme();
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

    if (targetX - shadowMargin < screenRect.left()) targetX = screenRect.left() + shadowMargin;
    else if (targetX + dialogW - shadowMargin > screenRect.right()) targetX = screenRect.right() - dialogW + shadowMargin;

    if (targetY < screenRect.top()) targetY = globalPos.y() + height() - shadowMargin; 
    chatDialog->move(targetX, targetY);
}

// ================= SettingsDialog 的实现 =================
SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent) {
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    settings = new QSettings(configPath, QSettings::IniFormat, this);

    setWindowTitle("AI 接口设置");
    setFixedSize(450, 400);
    setStyleSheet("QDialog { background-color: #f9f9f9; } QLineEdit, QTextEdit, QComboBox { border: 1px solid #ccc; border-radius: 5px; padding: 5px; } QPushButton { background-color: #ff8c00; color: white; border-radius: 5px; padding: 5px 15px; font-weight: bold; }");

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