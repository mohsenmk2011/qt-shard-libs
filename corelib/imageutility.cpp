#include "imageutility.h"

ImageUtility::ImageUtility(QObject *parent) : FileUtility(parent)
{
    m_image =QImage();
    m_ImageBytes={};
}
ImageUtility::ImageUtility(QByteArray imgBytes) :ImageUtility()
{
    loadFromData(imgBytes);
}

ImageUtility::ImageUtility(QImage img)
{
    m_image=img;
}
ImageUtility::ImageUtility(QString path) :ImageUtility()
{
    loadFromPath(path);
}

bool ImageUtility::save(QUrl imageUrl)
{
    qDebug()<<"image url => "<<imageUrl;
    qDebug()<<"image path => "<<imageUrl.path();
    if(imageUrl.isEmpty())
    {
        ApplicationPath ap;
        imageUrl = QUrl::fromLocalFile(ap.randomImagePath());
    }
    if(m_image.save(imageUrl.toLocalFile()))
    {
        qDebug()<<"image url => "<<imageUrl;
        qDebug()<<"image path => "<<imageUrl.path();
        qDebug()<<"image url => tostring => "<<imageUrl.toString();
        emit imageSaved(imageUrl.toString());
        return true;
    }
    return false;
}

QImage ImageUtility::image()
{
    return m_image;
}

int ImageUtility::imgWidth()
{
    return m_image.width();
}

int ImageUtility::imgHeight()
{
    return m_image.height();
}

void ImageUtility::setImage(QImage img)
{
    m_image=img;
    emit imageChanged();
}

bool ImageUtility::loadFromPath(QUrl url)
{
    qDebug()<<"load image from image path => " << url;
    qDebug()<<"path.toLocalFile() => " << url.toLocalFile();
    qDebug()<<"path.path() => " << url.path();
    qDebug()<<"path.path() => " << url.toString();
    QString ttt = "";
    /// check if the url is content url or not
    if(url.toString().contains("content://"))
    {
        ttt = url.toString();
    }
    else
    {
        ttt = url.toLocalFile();
    }

    QFile imgFile(ttt);
    if(!imgFile.exists()){
        qCritical()<<"Image File Not Exists";
        return false;
    }
    if(!imgFile.open(QIODevice::ReadOnly)){
        qCritical()<<"Image File Not Opened";
        return false;
    }
    m_ImageBytes=imgFile.readAll();
    qDebug()<<"image Bytes Count=>"<<m_ImageBytes.count();

    bool isOpend= m_image.loadFromData(m_ImageBytes);

    if(!isOpend){
        return false;
        qCritical()<<"Image was not loaded !";
    }
    emit imageLoadingStateChanged(isOpend);
    return true;
}

bool ImageUtility::loadFromData(QByteArray base64Data)
{
    return m_image.loadFromData(base64Data);
}

void ImageUtility::crop(int x,int y,int width,int height )
{
    setImage(image().copy(x,y,width,height));
}


bool ImageUtility::clip(QRectF rect, double scale)
{
    if (m_image.isNull() || !std::isfinite(scale) || scale <= 0.0)
        return false;

    const QSize originalSize = m_image.size();

    QRectF sourceRect(
        rect.x() / scale,
        rect.y() / scale,
        rect.width() / scale,
        rect.height() / scale
        );

    QRect cropRect = sourceRect.toAlignedRect();

    const QRect imageBounds(QPoint(0, 0), originalSize);

    if (cropRect.isEmpty() || !imageBounds.contains(cropRect)) {
        qWarning() << "Invalid crop:" << cropRect
                   << "Image bounds:" << imageBounds;
        return false;
    }

    QImage croppedImage = m_image.copy(cropRect);

    if (croppedImage.isNull())
        return false;

    setImage(croppedImage);

    qDebug() << "Original image:" << originalSize;
    qDebug() << "Cropped image:" << croppedImage.size();

    return true;
}



// void ImageUtility::rotate(int angel)
// {
//     if(angel==0||angel==360){
//         return;
//     }
//     QPoint center = image().rect().center();
//     QMatrix matrix;
//     matrix.translate(center.x(), center.y());
//     matrix.rotate(angel);
//     QImage dstImg = image().transformed(matrix);
//     setImage(dstImg);
//     //    QPixmap dstPix = QPixmap::fromImage(dstImg);
// }


void ImageUtility::resize(int width, int height)
{
    if (m_image.isNull() || width <= 0 || height <= 0) {
        qWarning() << "Invalid resize dimensions";
        return;
    }

    QImage resized = m_image.scaled(
        QSize(width, height),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    if (!resized.isNull())
        setImage(resized);
}


QByteArray ImageUtility::imageBytes()
{
    QByteArray ba;
    QBuffer buffer(&ba);
    buffer.open(QIODevice::WriteOnly);
    image().save(&buffer,"JPEG");
    return  ba;
}

QString ImageUtility::base64Img(){
    QByteArray barray;
    QBuffer buffer(&barray);
    m_image.save(&buffer,"JPG");
    return QString::fromLatin1(barray.toBase64().data());
}

QString ImageUtility::htmlImg(bool copyToClipboard){
    qDebug()<<"return htm image =>";
    QString t=QString("<img src=\"data:image/png;base64,%1\"/>").arg(base64Img());
    qDebug()<< "html tag => commented :)";//<<t;
    if(copyToClipboard){
        QClipboard *cb=QGuiApplication::clipboard();
        cb->setText(t);
    }
    return t;
}

bool ImageUtility::loadImageFromClipboard(){
    qDebug()<<"load image from clipboard => ";
    const QClipboard *cb=QGuiApplication::clipboard();
    const QMimeData *md=cb->mimeData();
    if(md->hasImage()){
        setImage(cb->image());
        return true;
    }
    else{
        return false;
    }
    return false;
}

bool ImageUtility::loadFromBase64String(QString base64)
{
    base64=decodeBase64(base64);
    if(base64.isNull()||base64.isEmpty()){
        return false;
    }
    QByteArray ba=QByteArray::fromBase64(base64.toUtf8());
    return loadFromData(ba);
}

QString ImageUtility::decodeBase64(QString base64)
{
    if(!base64.contains("base64")){
        if(base64.contains("data:,")){
            base64=base64.remove(0,5);
        }
    }
    if(base64.contains("data:image")&&base64.contains("base64")){
        auto index=base64.indexOf("base64");
        //        qWarning()<<"index=> "<<index;
        //        qWarning()<<"str=> "<<base64;
        base64=base64.remove(0,index+7);
        //        qWarning()<<"base64=> "<<base64;
    }
    return base64;
}

