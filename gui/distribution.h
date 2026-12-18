#ifndef DISTRIBUTION_H
#define DISTRIBUTION_H
#include <QtWidgets>
#include <QtSvg/QSvgGenerator>
#include <array>
#include "operations.h"

// 同一份绘图函数用于窗口显示、PNG 和 SVG，导出结果与预览一致。
class Distribution : public QWidget {
    QString title;
    std::array<int, 5> counts{};
    int total = 0;
    double low = 0, high = 0, average = 0;

  public:
    Distribution(const DataStore &db, const QString &cls, const QString &code,
                 QWidget *parent = nullptr)
        : QWidget(parent) {
        title = cls + GuiOps::text(" 班 · ") + GuiOps::text(courseNameOf(db, GuiOps::bytes(code)));
        double sum = 0;
        for (const auto &st : searchStudents(db, GuiOps::bytes(cls), ""))
            for (const auto &sc : getScoresByStudent(db, st.getId()))
                if (GuiOps::text(sc.getCourseCode()) == code) {
                    double v = sc.getValue();
                    if (!total) {
                        low = v;
                        high = v;
                    }
                    low = std::min(low, v);
                    high = std::max(high, v);
                    sum += v;
                    ++total;
                    ++counts[v < 60 ? 0 : v < 70 ? 1 : v < 80 ? 2 : v < 90 ? 3 : 4];
                }
        if (total)
            average = sum / total;
        setMinimumSize(720, 420);
    }
    int sampleCount() const { return total; }
    void paint(QPainter &painter, const QRectF &area) const {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(area.topLeft());
        painter.scale(area.width() / 900.0, area.height() / 500.0);
        painter.fillRect(QRectF(0, 0, 900, 500), Qt::white);
        painter.setPen(QColor("#173f83"));
        painter.setFont(QFont("Microsoft YaHei UI", 17, QFont::Bold));
        painter.drawText(QRectF(28, 18, 844, 45), Qt::AlignCenter, title);
        painter.setFont(QFont("Microsoft YaHei UI", 11));
        if (!total) {
            painter.drawText(QRectF(20, 100, 860, 240), Qt::AlignCenter,
                             GuiOps::text("该班级、课程暂无成绩数据"));
            painter.restore();
            return;
        }
        const QStringList colors = {"#dc5050", "#e2a141", "#5b9bbe", "#3673c9", "#24a17e"};
        const QStringList labels = {"<60", "60~<70", "70~<80", "80~<90", "90~100"};
        double angle = 90;
        for (int i = 0; i < 5; ++i) {
            double span = 360.0 * counts[i] / total;
            painter.setPen(Qt::white);
            painter.setBrush(QColor(colors[i]));
            painter.drawPie(QRectF(48, 112, 255, 255), qRound(angle * 16), -qRound(span * 16));
            angle -= span;
            double ratio = double(counts[i]) / total;
            int y = 104 + i * 53;
            painter.setPen(QColor("#334155"));
            painter.drawText(QRectF(348, y, 105, 30), Qt::AlignVCenter, labels[i]);
            painter.fillRect(QRectF(455, y, 270, 28), QColor("#edf2f8"));
            painter.fillRect(QRectF(455, y, 270 * ratio, 28), QColor(colors[i]));
            painter.drawText(QRectF(737, y, 150, 30), Qt::AlignVCenter,
                             QString::number(counts[i]) + GuiOps::text(" 人 / ") +
                                 QString::number(ratio * 100, 'f', 1) + "%");
        }
        painter.setPen(QColor("#475569"));
        QString footer = GuiOps::text("样本 ") + QString::number(total) +
                         GuiOps::text(" 人    平均 ") + QString::number(average, 'f', 1) +
                         GuiOps::text("    最高 ") + QString::number(high, 'f', 1) +
                         GuiOps::text("    最低 ") + QString::number(low, 'f', 1) +
                         GuiOps::text("    及格率 ") +
                         QString::number(100.0 * (total - counts[0]) / total, 'f', 1) + "%";
        painter.drawText(QRectF(20, 416, 860, 42), Qt::AlignCenter, footer);
        painter.restore();
    }
    bool exportImage(const QString &path) const {
        if (path.endsWith(".svg", Qt::CaseInsensitive)) {
            QSvgGenerator svg;
            svg.setFileName(path);
            svg.setSize(QSize(900, 500));
            svg.setViewBox(QRect(0, 0, 900, 500));
            QPainter painter(&svg);
            if (!painter.isActive())
                return false;
            paint(painter, QRectF(0, 0, 900, 500));
            painter.end();
            return QFileInfo(path).size() > 0;
        }
        QImage image(1800, 1000, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        paint(painter, image.rect());
        painter.end();
        return image.save(path, "PNG");
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        paint(painter, rect());
    }
};
#endif
