#include <QApplication>
#include "petwindow.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
	a.setApplicationName("FROM_CD_AIYIR"); a.setOrganizationName("AiCaeAssistant");
    //禁止关闭最后一个窗口时自动退出程序
    a.setQuitOnLastWindowClosed(false); 
    PetWindow w;
    w.move(500, 300); // 强制定位，千万别用屏幕居中
    w.show();
    return a.exec();
}