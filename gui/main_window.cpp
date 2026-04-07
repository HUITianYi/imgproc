#include "main_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "filters.h"
#include "image.h"

static QString tagForMode(const QString &mode, int threshold, bool preblur, int amount, bool gray)
{
    QString t = "_" + mode;
    if (mode == "sobel")
    {
        if (preblur)
            t += "_preblur";
        if (threshold > 0)
            t += "_t" + QString::number(threshold);
    }
    else if (mode == "unsharp")
    {
        t += "_a" + QString::number(amount);
    }
    else if (mode == "histeq")
    {
        if (gray)
            t += "_gray";
    }
    return t;
}

static QString addTagBeforeExt(const QString &path, const QString &tag)
{
    QFileInfo fi(path);
    QString base = fi.completeBaseName();
    QString suffix = fi.suffix();
    QString name = base + tag;
    if (!suffix.isEmpty())
        name += "." + suffix;
    return fi.dir().filePath(name);
}

static ImageRGB qimageToRgb(const QImage &img)
{
    QImage src = img.convertToFormat(QImage::Format_RGB888);
    ImageRGB out;
    out.w = src.width();
    out.h = src.height();
    out.p.resize(static_cast<std::size_t>(out.w) * static_cast<std::size_t>(out.h) * 3u);

    const int stride = src.bytesPerLine();
    const std::uint8_t *bits = src.bits();
    for (int y = 0; y < out.h; ++y)
    {
        const std::uint8_t *row = bits + y * stride;
        std::uint8_t *dst = out.p.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(out.w) * 3u;
        std::copy(row, row + out.w * 3, dst);
    }
    return out;
}

static QImage rgbToQimage(const ImageRGB &rgb)
{
    if (!valid(rgb))
        return QImage();
    QImage img(rgb.w, rgb.h, QImage::Format_RGB888);
    const int stride = img.bytesPerLine();
    std::uint8_t *bits = img.bits();
    for (int y = 0; y < rgb.h; ++y)
    {
        const std::uint8_t *src = rgb.p.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(rgb.w) * 3u;
        std::uint8_t *row = bits + y * stride;
        std::copy(src, src + rgb.w * 3, row);
    }
    return img;
}

static QImage grayToQimage(const ImageGray &g)
{
    if (!valid(g))
        return QImage();
    QImage img(g.w, g.h, QImage::Format_Grayscale8);
    const int stride = img.bytesPerLine();
    std::uint8_t *bits = img.bits();
    for (int y = 0; y < g.h; ++y)
    {
        const std::uint8_t *src = g.p.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(g.w);
        std::uint8_t *row = bits + y * stride;
        std::copy(src, src + g.w, row);
    }
    return img;
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    QWidget *root = new QWidget(this);
    setCentralWidget(root);
    setWindowTitle("imgproc");

    m_openBtn = new QPushButton("选择图片", this);
    m_applyBtn = new QPushButton("处理/预览", this);
    m_saveBtn = new QPushButton("另存为", this);
    m_saveBtn->setEnabled(false);

    m_mode = new QComboBox(this);
    m_mode->addItem("sobel");
    m_mode->addItem("sharpen");
    m_mode->addItem("unsharp");
    m_mode->addItem("histeq");

    m_threshold = new QSpinBox(this);
    m_threshold->setRange(0, 255);
    m_threshold->setValue(40);

    m_preblur = new QCheckBox("Sobel 预平滑", this);
    m_preblur->setChecked(true);

    m_amount = new QSpinBox(this);
    m_amount->setRange(0, 300);
    m_amount->setValue(150);

    m_blurPasses = new QSpinBox(this);
    m_blurPasses->setRange(1, 10);
    m_blurPasses->setValue(3);

    m_gray = new QCheckBox("输出灰度", this);
    m_gray->setChecked(false);

    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::chooseInput);
    connect(m_applyBtn, &QPushButton::clicked, this, &MainWindow::apply);
    connect(m_saveBtn, &QPushButton::clicked, this, &MainWindow::saveAs);
    connect(m_mode, &QComboBox::currentTextChanged, this, &MainWindow::updateControls);

    QGroupBox *ctrl = new QGroupBox("参数", this);
    QGridLayout *ctrlGrid = new QGridLayout(ctrl);
    ctrlGrid->addWidget(new QLabel("模式", this), 0, 0);
    ctrlGrid->addWidget(m_mode, 0, 1);
    ctrlGrid->addWidget(new QLabel("Sobel 阈值", this), 1, 0);
    ctrlGrid->addWidget(m_threshold, 1, 1);
    ctrlGrid->addWidget(m_preblur, 2, 0, 1, 2);
    ctrlGrid->addWidget(new QLabel("Unsharp 强度(%)", this), 3, 0);
    ctrlGrid->addWidget(m_amount, 3, 1);
    ctrlGrid->addWidget(new QLabel("Unsharp 模糊次数", this), 4, 0);
    ctrlGrid->addWidget(m_blurPasses, 4, 1);
    ctrlGrid->addWidget(m_gray, 5, 0, 1, 2);

    QVBoxLayout *left = new QVBoxLayout();
    left->addWidget(m_openBtn);
    left->addWidget(ctrl);
    left->addWidget(m_applyBtn);
    left->addWidget(m_saveBtn);
    left->addStretch(1);

    m_beforeLabel = new QLabel(this);
    m_beforeLabel->setAlignment(Qt::AlignCenter);
    m_afterLabel = new QLabel(this);
    m_afterLabel->setAlignment(Qt::AlignCenter);

    QScrollArea *beforeArea = new QScrollArea(this);
    beforeArea->setWidgetResizable(true);
    beforeArea->setWidget(m_beforeLabel);

    QScrollArea *afterArea = new QScrollArea(this);
    afterArea->setWidgetResizable(true);
    afterArea->setWidget(m_afterLabel);

    QGridLayout *grid = new QGridLayout(root);
    grid->addLayout(left, 0, 0, 2, 1);
    grid->addWidget(new QLabel("原图", this), 0, 1);
    grid->addWidget(new QLabel("处理后", this), 0, 2);
    grid->addWidget(beforeArea, 1, 1);
    grid->addWidget(afterArea, 1, 2);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);

    updateControls();
}

void MainWindow::updateControls()
{
    const QString m = m_mode->currentText();
    const bool sobel = (m == "sobel");
    const bool unsharp = (m == "unsharp");
    const bool histeq = (m == "histeq");

    m_threshold->setEnabled(sobel);
    m_preblur->setEnabled(sobel);
    m_amount->setEnabled(unsharp);
    m_blurPasses->setEnabled(unsharp);
    m_gray->setEnabled(histeq);
}

void MainWindow::chooseInput()
{
    QString path = QFileDialog::getOpenFileName(this, "选择图片", QString(),
                                                "Images (*.png *.jpg *.jpeg *.bmp *.ppm *.pgm);;All Files (*.*)");
    if (path.isEmpty())
        return;

    QImageReader r(path);
    r.setAutoTransform(true);
    QImage img = r.read();
    if (img.isNull())
    {
        QMessageBox::warning(this, "读取失败", r.errorString());
        return;
    }

    m_inputPath = path;
    m_before = img;
    m_after = QImage();
    setPreviewImages(m_before, m_after);
    m_saveBtn->setEnabled(false);
}

void MainWindow::apply()
{
    if (m_before.isNull())
    {
        QMessageBox::information(this, "提示", "先选择一张图片");
        return;
    }

    const QString mode = m_mode->currentText();
    const int threshold = m_threshold->value();
    const bool preblur = m_preblur->isChecked();
    const int amount = m_amount->value();
    const int blurPasses = m_blurPasses->value();
    const bool gray = m_gray->isChecked();

    ImageRGB src = qimageToRgb(m_before);
    if (!valid(src))
    {
        QMessageBox::warning(this, "处理失败", "输入图像格式不支持");
        return;
    }

    if (mode == "sobel")
    {
        ImageGray g = rgb_to_gray(src);
        if (preblur)
            g = gaussian3x3_gray(g);
        ImageGray e = sobel_edges(g, threshold);
        m_after = grayToQimage(e);
    }
    else if (mode == "sharpen")
    {
        ImageRGB out = sharpen3x3(src);
        m_after = rgbToQimage(out);
    }
    else if (mode == "unsharp")
    {
        ImageRGB out = unsharp_mask(src, amount, blurPasses);
        m_after = rgbToQimage(out);
    }
    else if (mode == "histeq")
    {
        if (gray)
        {
            ImageGray g = rgb_to_gray(src);
            ImageGray e = hist_equalize_gray(g);
            m_after = grayToQimage(e);
        }
        else
        {
            ImageRGB e = hist_equalize_luma(src);
            m_after = rgbToQimage(e);
        }
    }

    if (m_after.isNull())
    {
        QMessageBox::warning(this, "处理失败", "算法输出为空");
        return;
    }

    setPreviewImages(m_before, m_after);
    m_saveBtn->setEnabled(true);
}

QString MainWindow::defaultOutputPath(const QString &outDir) const
{
    if (m_inputPath.isEmpty())
        return QString();

    QString base = m_inputPath;
    QString tag = tagForMode(m_mode->currentText(), m_threshold->value(), m_preblur->isChecked(), m_amount->value(), m_gray->isChecked());
    if (m_mode->currentText() == "unsharp" && m_blurPasses->value() > 1)
        tag += "_b" + QString::number(m_blurPasses->value());
    QString tagged = addTagBeforeExt(base, tag);

    if (!outDir.isEmpty())
    {
        QFileInfo fi(tagged);
        return QDir(outDir).filePath(fi.fileName());
    }
    return tagged;
}

void MainWindow::saveAs()
{
    if (m_after.isNull())
        return;

    QString def = defaultOutputPath();
    QString path = QFileDialog::getSaveFileName(this, "保存处理结果", def, "PNG (*.png);;JPG (*.jpg *.jpeg);;BMP (*.bmp)");
    if (path.isEmpty())
        return;

    QImageWriter w(path);
    if (!w.write(m_after))
    {
        QMessageBox::warning(this, "保存失败", w.errorString());
        return;
    }
}

void MainWindow::setPreviewImages(const QImage &before, const QImage &after)
{
    if (!before.isNull())
        m_beforeLabel->setPixmap(QPixmap::fromImage(before));
    else
        m_beforeLabel->setText("未选择图片");

    if (!after.isNull())
        m_afterLabel->setPixmap(QPixmap::fromImage(after));
    else
        m_afterLabel->setText("未处理");
}
