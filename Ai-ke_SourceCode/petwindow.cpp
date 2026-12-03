#include "petwindow.h"
#include <QScreen>
#include <QLabel>
#include <QFile>
#include <QCoreApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QGraphicsDropShadowEffect>
#include <QScrollBar>
#include <QRegularExpression>
#include <QMenu>
#include <QGuiApplication>
#include <QApplication>
#include <QDebug>
#include <QMessageAuthenticationCode>
#include <QCryptographicHash>
#include <QByteArray>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QInputDialog>
#include <QMessageBox>
#include <QPainter>
#include <QPaintEvent>

// =========================================================================
// 🌟 高阶加密模块：基于 HMAC-SHA256 的流加密算法
// =========================================================================
const QByteArray SECRET_SALT = "AiC-Girl-Super-Secret-Salt-2024";

QString encryptString(const QString &plainText) {
    if (plainText.isEmpty()) return "";
    
    QByteArray data = plainText.toUtf8();
    QByteArray encrypted;
    
    // 每次加密生成一个随机 16 字节的 IV（初始化向量），保证相同密码每次加密结果不同
    QByteArray iv(16, 0);
    for(int i=0; i<16; ++i) iv[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    
    QByteArray keyStream;
    int blockCount = (data.size() / 32) + 1;
    
    // 利用 HMAC-SHA256 生成足够长的密钥流
    for (int i = 0; i < blockCount; ++i) {
        QByteArray blockIv = iv + QByteArray::number(i);
        QMessageAuthenticationCode mac(QCryptographicHash::Sha256, SECRET_SALT);
        mac.addData(blockIv);
        keyStream.append(mac.result());
    }
    
    // 将明文与密钥流进行异或
    for (int i = 0; i < data.size(); ++i) {
        encrypted.append(data[i] ^ keyStream[i]);
    }
    
    // 把 IV 放在密文最前面，方便解密时使用
    QByteArray finalData = iv + encrypted;
    return QString(finalData.toBase64());
}

QString decryptString(const QString &cipherText) {
    if (cipherText.isEmpty()) return "";
    
    QByteArray finalData = QByteArray::fromBase64(cipherText.toUtf8());
    if (finalData.size() < 16) return ""; // 数据损坏
    
    // 剥离出前 16 字节的 IV 和后面的密文
    QByteArray iv = finalData.left(16);
    QByteArray encrypted = finalData.mid(16);
    QByteArray decrypted;
    
    QByteArray keyStream;
    int blockCount = (encrypted.size() / 32) + 1;
    
    // 用相同的 IV 生成相同的密钥流
    for (int i = 0; i < blockCount; ++i) {
        QByteArray blockIv = iv + QByteArray::number(i);
        QMessageAuthenticationCode mac(QCryptographicHash::Sha256, SECRET_SALT);
        mac.addData(blockIv);
        keyStream.append(mac.result());
    }
    
    // 再次异或还原明文
    for (int i = 0; i < encrypted.size(); ++i) {
        decrypted.append(encrypted[i] ^ keyStream[i]);
    }
    
    return QString(decrypted);
}
// =========================================================================

// 自定义一个带透明度的 QLabel
class TransparentLabel : public QLabel {
public:
    qreal opacityValue = 1.0; 

    TransparentLabel(QWidget *parent = nullptr) : QLabel(parent) {}

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        if (pixmap().isNull()) return;

        QPainter painter(this);
        painter.setOpacity(opacityValue); // 设置透明度
        painter.setRenderHint(QPainter::SmoothPixmapTransform); // 开启平滑抗锯齿

        // 🌟 核心：计算等比例缩放，并居中显示
        // 获取当前标签的实际大小（整个白板大小）
        QSize labelSize = this->size();
        
        // 把原图按比例缩放到能放进 labelSize 里面
        QSize targetSize = labelSize * 1.2; 
        QPixmap scaledPixmap = pixmap().scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        
        // 计算居中位置
        int x = (labelSize.width() - scaledPixmap.width()) / 2;
        int y = (labelSize.height() - scaledPixmap.height()) / 2;

        // 绘制图片
        painter.drawPixmap(x, y, scaledPixmap);
    }
};

// ================= ChatDialog 的实现 =================
ChatDialog::ChatDialog(QWidget *parent) : QWidget(parent) {
    // 网络管理器
    networkManager = new QNetworkAccessManager(this);
    
    // 无边框 + 置顶 + 不显示在任务栏
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    
    // 窗口整体透明
    setAttribute(Qt::WA_TranslucentBackground);

    // =========================================================
    // 🌟 核心修改 1：动态计算屏幕的 1/8 大小
    // =========================================================
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenRect = screen->availableGeometry();
    
    // 计算比例：宽度取屏幕的 1/4，高度取屏幕的 1/2
    int dialogWidth = screenRect.width() / 4;  
    int dialogHeight = screenRect.height() / 2; 

    // 限制最小尺寸，防止在一些奇葩分辨率下窗口太小没法用
    if (dialogWidth < 300) dialogWidth = 300;
    if (dialogHeight < 400) dialogHeight = 400;
    
    // 预留阴影边距
    int shadowMargin = 15;
    
    // 整个透明弹窗的总大小 = 白板大小 + 阴影边距
    setFixedSize(dialogWidth + shadowMargin * 2, dialogHeight + shadowMargin * 2);
    // =========================================================

    // 1. 最外层布局（留出阴影边距）
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(shadowMargin, shadowMargin, shadowMargin, shadowMargin);

    // 2. 白色底色容器（它负责纯白色的背景）
    QWidget *whiteBox = new QWidget(this);
    // 🌟 这里你可以随便改颜色，比如 #ffffff 是纯白，#f0f0f0 是浅灰
    whiteBox->setStyleSheet("background-color: #ffffff; border-radius: 10px;"); 
    mainLayout->addWidget(whiteBox);

    // 3. 🌟 用来垫底的背景图片 QLabel
    QLabel *bgImageLabel = new QLabel(whiteBox); 
    bgImageLabel->setGeometry(0, 0, dialogWidth, dialogHeight); // 尺寸和白板完全一致
    QString imagePath = QString(PROJECT_SOURCE_DIR) + "/images/ai-ke_GirdGirl.png";
	QPixmap bgPixmap(imagePath);
    
    if (!bgPixmap.isNull()) {
        TransparentLabel *bgImageLabel = new TransparentLabel(whiteBox); 
        bgImageLabel->setPixmap(bgPixmap);
        // 透视效果
        bgImageLabel->opacityValue = 0.3;

        // 标签铺满白板，图片在中间
        bgImageLabel->setGeometry(0, 0, dialogWidth, dialogHeight);
        bgImageLabel->setAlignment(Qt::AlignCenter);

    } else {
        qDebug() << "❌ 背景图片没加载出来，检查路径！";
    }
    
    // 🌟 极其关键：让鼠标点击穿透背景图，这样你的输入框和聊天区才能被点到！
    bgImageLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    bgImageLabel->lower(); 

    // 4. 阴影特效（作用在白色容器上）
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);               
    shadow->setColor(QColor(0, 0, 0, 80));   
    shadow->setOffset(0, 4);                 
    whiteBox->setGraphicsEffect(shadow);     

    // 5. 内部布局（用来放聊天记录和输入框）
    QVBoxLayout *innerLayout = new QVBoxLayout(whiteBox);
    innerLayout->setContentsMargins(15, 15, 15, 15);
    
    // 聊天记录区（必须设为透明背景，否则会挡住图片）
    chatHistory = new QTextEdit(whiteBox);
    chatHistory->setStyleSheet("border: none; background-color: transparent; font-size: 13px;"); 
    chatHistory->setReadOnly(true);
    innerLayout->addWidget(chatHistory);

    // 底部输入区
    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputBox = new QLineEdit(whiteBox);
    inputBox->setPlaceholderText("跟我聊点什么吧...");
    // 输入框加一点半透明白底，防止背景太花看不清字
    inputBox->setStyleSheet("border: 1px solid #ccc; border-radius: 15px; padding: 5px 10px; background-color: rgba(255, 255, 255, 200);");
    inputBox->setMinimumHeight(30);
    
    QPushButton *sendBtn = new QPushButton("发送", whiteBox);
    sendBtn->setStyleSheet("background-color: #8f91d7; color: white; border-radius: 15px; padding: 5px 15px;");
    sendBtn->setMinimumHeight(30);
    
    inputLayout->addWidget(inputBox);
    inputLayout->addWidget(sendBtn);
    innerLayout->addLayout(inputLayout);

    // 绑定发送按钮事件
    connect(sendBtn, &QPushButton::clicked, this, [this]() {
        QString text = inputBox->text().trimmed();
        if (!text.isEmpty()) {
            appendMessage(text, true);
            inputBox->clear();
            
            appendMessage("思考中...咕叽咕叽...", false); 
            sendToAI(text); 
        }
    });
    
    // 绑定回车键事件
    connect(inputBox, &QLineEdit::returnPressed, sendBtn, &QPushButton::click);
}

void ChatDialog::appendMessage(const QString &msg, bool isUser) {
    // 统一的名字颜色（用你界面上的紫色 #8f91d7）
    QString nameColor = isUser ? "#c5ad24" : "#8f91d7"; 
    QString name = isUser ? "仿真狂人" : "珂";
    
    // 如果是用户发的
    if (isUser) {
        QString safeMsg = msg.toHtmlEscaped(); // 防注入
        safeMsg.replace("\n", "<br>");
        // 名字加粗，内容黑色
        chatHistory->append(QString("<span style='color:%1; font-weight:bold;'>%2:</span><br><span style='color:black;'>%3</span><br>")
                            .arg(nameColor, name, safeMsg));
        return;
    }

    // 如果是 AI 返回的，处理一下简单的 Markdown 格式
    QString htmlMsg = msg.toHtmlEscaped(); 
    htmlMsg.replace(QRegularExpression("\\*\\*(.*?)\\*\\*"), "<b>\\1</b>");
    htmlMsg.replace(QRegularExpression("`(.*?)`"), "<code style='background-color:#eee; padding:2px; border-radius:3px;'>\\1</code>");
    htmlMsg.replace(QRegularExpression("```(.*?)```"), "<pre style='background-color:#f4f4f4; padding:5px; border-radius:5px; font-size:11px;'>\\1</pre>");
    htmlMsg.replace("\n", "<br>");

    // 名字加粗，内容深灰色
    chatHistory->append(QString("<span style='color:%1; font-weight:bold;'>%2:</span><br><span style='color:#333;'>%3</span><br>")
                        .arg(nameColor, name, htmlMsg));
    
    // 自动滚动到底部
    chatHistory->verticalScrollBar()->setValue(chatHistory->verticalScrollBar()->maximum());
}

// ================= PetWindow 的实现 =================
PetWindow::PetWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground); 
    setFixedSize(120, 120);
    
    QLabel *bgLabel = new QLabel(this);
    bgLabel->setFixedSize(120, 120);
    
    // 直接加载你的图片，缩放以适应窗口
    QString imagePath = QString(PROJECT_SOURCE_DIR) + "/images/ai-ke_GirdGirl.png";
    QPixmap pixmap(imagePath);
    bgLabel->setPixmap(pixmap.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    bgLabel->move(0, 0);
    
    // 确保这个标签是纯透明的
    bgLabel->setStyleSheet("background: transparent;");
    bgLabel->setAttribute(Qt::WA_TransparentForMouseEvents); 

    chatDialog = new ChatDialog();
    chatDialog->hide();
    chatDialog->appendMessage("你好！我是AI-CAE桌面娘，珂～", false);

    hideTimer = new QTimer(this);
    hideTimer->setSingleShot(true);
    hideTimer->setInterval(150); // 延迟 150 毫秒隐藏
    connect(hideTimer, &QTimer::timeout, this, [this]() {
        if (!underMouse() && !chatDialog->underMouse()) {
            chatDialog->hide();
        }
    });
}

void PetWindow::enterEvent(QEnterEvent *event) {
    Q_UNUSED(event);
    hideTimer->stop(); 
    
    // 显示前先算好位置
    updateChatDialogPosition(); 
    
    chatDialog->show();
}

void PetWindow::leaveEvent(QEvent *event) {
    Q_UNUSED(event);
    hideTimer->start();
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
        
        // 🌟 限制珂不出界
        QScreen *screen = QGuiApplication::screenAt(event->globalPosition().toPoint());
        if (screen) {
            QRect screenRect = screen->availableGeometry();
            
            // 保证左边和上边不出界
            if (newPos.x() < screenRect.left()) newPos.setX(screenRect.left());
            if (newPos.y() < screenRect.top()) newPos.setY(screenRect.top());
            
            // 保证右边和下边不出界
            if (newPos.x() + width() > screenRect.right()) newPos.setX(screenRect.right() - width());
            if (newPos.y() + height() > screenRect.bottom()) newPos.setY(screenRect.bottom() - height());
        }

        move(newPos);
        
        // 如果聊天框开着，让它跟着动
        if (chatDialog->isVisible()) {
            updateChatDialogPosition(); 
        }
        
        event->accept();
    }
}

// 处理右键菜单
void PetWindow::contextMenuEvent(QContextMenuEvent *event) {
    QMenu menu(this);
    
    QAction *settingsAction = menu.addAction("设置 AI接口");
    QAction *quitAction = menu.addAction("关闭 AI桌面助手");
    
    menu.setStyleSheet("QMenu { background-color: white; border: 1px solid #ccc; }"
                       "QMenu::item { padding: 5px 20px; color: black; }"
                       "QMenu::item:selected { background-color: #ff8c00; color: white; }");

    QAction *selectedAction = menu.exec(event->globalPos());
    
    if (selectedAction == settingsAction) {
        // 🌟 核心修改：用 new 创建在堆上，并且不要传 this 作为父对象（或者用 Qt::Window 作为父）
        // 加上 Qt::WA_DeleteOnClose 属性，这样关闭弹窗时它会自动销毁，绝不牵连主窗口！
        SettingsDialog *dialog = new SettingsDialog(nullptr); 
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
        
    } else if (selectedAction == quitAction) {
        QApplication::quit();
    }
}

// 大模型接入
void ChatDialog::sendToAI(const QString &userMessage) {
    // 读取本地 config.ini 配置
    QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/config.ini";
    QSettings settings(configPath, QSettings::IniFormat);
    
    // 🌟 先读取当前选中的配置名字
    QString currentConfig = settings.value("CurrentConfig").toString();
    if (currentConfig.isEmpty()) {
        appendMessage("请先在右键菜单里设置 AI 接口！", false);
        return;
    }

    // 🌟 进组读取对应的参数
    settings.beginGroup(currentConfig);
    QString encryptedKey = settings.value("apiKey").toString();
    QString apiKey = decryptString(encryptedKey); 
    QString apiUrl = settings.value("apiUrl", "https://api.deepseek.com/chat/completions").toString();
    QString modelName = settings.value("modelName", "deepseek-chat").toString();
    QString systemPrompt = settings.value("systemPrompt", "你是一个可爱的桌面助手，擅长计算机辅助工程仿真计算，叫珂。回复要简短、傲娇、可爱。").toString();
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

    // 2. 加入“角色设定”（系统提示词）
    if (!systemPrompt.trimmed().isEmpty()) {
        QJsonObject sysObj;
        sysObj["role"] = "system";
        sysObj["content"] = systemPrompt;
        messagesArray.append(sysObj);
    }

    // 3. 加入用户当前的输入
    QJsonObject messageObj;
    messageObj["role"] = "user";
    messageObj["content"] = userMessage;
    messagesArray.append(messageObj);

    // 4. 构建 JSON 数据
    QJsonObject json;
    json["model"] = modelName; // 使用弹窗里设置的模型名字
    json["messages"] = messagesArray;
    json["temperature"] = 0.7; // 创造力，0-2之间

    QJsonDocument doc(json);
    QByteArray postData = doc.toJson();

    // 5. 发送 POST 请求
    QNetworkReply *reply = networkManager->post(request, postData);

    // 6. 异步接收结果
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
                
                // 把 AI 的回答显示在聊天框里
                appendMessage(aiText, false);
            }
        } else {
            // 网络出错了
            appendMessage("网络好像断开了... " + reply->errorString(), false);
        }
        reply->deleteLater();
    });
}

void PetWindow::updateChatDialogPosition() {
    // 获取当前珂所在的屏幕
    QScreen *screen = QGuiApplication::screenAt(this->pos());
    if (!screen) screen = QGuiApplication::primaryScreen();
    QRect screenRect = screen->availableGeometry();

    // 珂的全局坐标（左上角）
    QPoint globalPos = mapToGlobal(QPoint(0, 0));
    
    int dialogW = chatDialog->width();
    int dialogH = chatDialog->height();
    
    // 预留的阴影边距（如果你代码里设了 15，这里就是 15）
    int shadowMargin = 15; 

    // 默认位置：在珂正上方居中
    int targetX = globalPos.x() + width() / 2 - dialogW / 2 + shadowMargin;
    int targetY = globalPos.y() - dialogH + shadowMargin; // 默认放在上方

    // 🌟 边界碰撞检测（X轴）
    // 如果左边超出屏幕，强行贴紧屏幕左边
    if (targetX - shadowMargin < screenRect.left()) {
        targetX = screenRect.left() + shadowMargin;
    }
    // 如果右边超出屏幕，强行贴紧屏幕右边
    else if (targetX + dialogW - shadowMargin > screenRect.right()) {
        targetX = screenRect.right() - dialogW + shadowMargin;
    }

    // 🌟 边界碰撞检测（Y轴）
    // 如果珂在屏幕最上面，上方放不下，就把聊天框放到珂下方
    if (targetY < screenRect.top()) {
        targetY = globalPos.y() + height() - shadowMargin; 
    }

    // 应用计算好的最终位置
    chatDialog->move(targetX, targetY);
}

// 保存函数实现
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

    // ================= 1. 先搭建所有的 UI 界面 =================
    
    // 顶部：配置选择区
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

    // 中间：输入区（先把它们 new 出来！）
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

    // 底部：保存按钮
    QPushButton *saveBtn = new QPushButton("保存并应用", this);
    mainLayout->addWidget(saveBtn);

    // ================= 2. 连接信号与槽 =================

    // 切换下拉框时，自动加载对应配置
    connect(configComboBox, &QComboBox::currentTextChanged, this, [this](const QString &text) {
        if (!text.isEmpty() && text != "新建配置...") {
            loadConfigToUI(text);
        }
    });

    // 监听用户在输入框里按回车或者点别处（触发重命名）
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

    // 点击“新增配置”按钮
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

    // 点击保存
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        saveCurrentConfig();
        accept(); 
    });

    // ================= 3. 最后才读取数据 =================
    // 等所有 UI 都准备好了，再去刷新列表和加载数据
    loadConfigList();
    
    QString currentConf = configComboBox->currentText();
    if (!currentConf.isEmpty()) {
        loadConfigToUI(currentConf);
    }
}

// 加载配置列表到下拉框
void SettingsDialog::loadConfigList() {
    configComboBox->blockSignals(true); // 防止刷新时触发事件
    configComboBox->clear();
    QStringList groups = settings->childGroups(); // 获取所有组名
    
    if (groups.isEmpty()) {
        // 🌟 如果是第一次运行，不仅创建名字，还要写入默认参数！
        configComboBox->addItem("默认配置");
        settings->setValue("CurrentConfig", "默认配置");
        
        settings->beginGroup("默认配置");
        settings->setValue("apiUrl", "https://api.deepseek.com/chat/completions");
        settings->setValue("modelName", "deepseek-chat");
        settings->setValue("systemPrompt", "你是一个可爱的桌面助手，擅长计算机辅助工程仿真计算，叫珂。回复要简短、傲娇、可爱。");
        settings->endGroup();
        settings->sync();
        
    } else {
        configComboBox->addItems(groups);
        QString currentConfig = settings->value("CurrentConfig", groups.first()).toString();
        configComboBox->setCurrentText(currentConfig);
    }
    
    configComboBox->blockSignals(false);
}

// 将指定配置加载到 UI
void SettingsDialog::loadConfigToUI(const QString &configName) {
    settings->beginGroup(configName);
    QString encKey = settings->value("apiKey", "").toString();
    apiKeyEdit->setText(encKey.isEmpty() ? "" : decryptString(encKey));
    apiUrlEdit->setText(settings->value("apiUrl", "").toString());
    modelEdit->setText(settings->value("modelName", "").toString());
    promptEdit->setText(settings->value("systemPrompt", "").toString());
    settings->endGroup();
}

// 保存当前 UI 内容到当前选中的配置
void SettingsDialog::saveCurrentConfig() {
    QString configName = configComboBox->currentText();
    if (configName.isEmpty()) return;

    settings->beginGroup(configName);
    // 🌟 保存并加密
    settings->setValue("apiKey", encryptString(apiKeyEdit->text()));
    settings->setValue("apiUrl", apiUrlEdit->text());
    settings->setValue("modelName", modelEdit->text());
    settings->setValue("systemPrompt", promptEdit->toPlainText());
    settings->endGroup();

    // 记录当前正在使用的配置名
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