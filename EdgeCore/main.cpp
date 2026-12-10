#include <QtCore/QCoreApplication>

#include <QDir>
#include <QFile>
#include <iostream>

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "xlsxdocument.h"
#include "xlsxchartsheet.h"
#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"
using namespace QXlsx;

#pragma execution_character_set("utf-8")

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (argc < 2)
    {
        std::cerr << "请输出UDE料号" << std::endl;
        return 0;
    }
    QString udePn = argv[1];

   // QString udePn = "23090-00006-EC";
    QString filePath = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/sourceFile/EdgeCore.xlsx");

    QFile file(filePath);
    if (!file.exists())
    {
        std::cerr << "文件不存在:" << filePath.toStdString() << std::endl;
        return 0;
    }
  

    Document xlsxR(filePath);
    if (!xlsxR.load()) // load excel file
    {
        std::cerr << "打开文件失败:" << filePath.toStdString() << std::endl;
        return 0;
    }

    QStringList header{"UdePn","CustomerPn","ModelName","EAN","Speed","Spec","PnDesc","LineRule"};

    QJsonObject obj;
    int startRow = 3;
    const auto& range = xlsxR.dimension();
    QString val;
    int targetRowIdx = 1;
    for (int r = startRow, row = range.rowCount(); r <= row; r++)
    {
        for (int c = range.firstColumn(), col = range.columnCount(); c <= col; c++) 
        {
            auto cellPtr = xlsxR.cellAt(r, c);
            if (!cellPtr) continue;
            val = cellPtr->readValue().toString();
            if (c == 1 && val == udePn)
            {
                targetRowIdx = r;
            }
            if (r != targetRowIdx) break;
           
            obj[header[c-1]] = val;
        }
    }  

    QJsonDocument doc(obj);
    QString str = doc.toJson(QJsonDocument::Compact);
    std::cout << str.toStdString() << std::endl;

   // return app.exec();
    return 0;
}
