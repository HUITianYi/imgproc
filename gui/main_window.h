#pragma once

#include <QImage>
#include <QMainWindow>

class QLabel;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void chooseInput();
    void apply();
    void saveAs();
    void updateControls();

    void setPreviewImages(const QImage &before, const QImage &after);
    QString defaultOutputPath(const QString &outDir = QString()) const;

    QString m_inputPath;
    QImage m_before;
    QImage m_after;

    QLabel *m_beforeLabel = nullptr;
    QLabel *m_afterLabel = nullptr;

    QPushButton *m_openBtn = nullptr;
    QPushButton *m_applyBtn = nullptr;
    QPushButton *m_saveBtn = nullptr;

    QComboBox *m_mode = nullptr;
    QSpinBox *m_threshold = nullptr;
    QCheckBox *m_preblur = nullptr;
    QSpinBox *m_amount = nullptr;
    QSpinBox *m_blurPasses = nullptr;
    QCheckBox *m_gray = nullptr;
};
