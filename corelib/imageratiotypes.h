#ifndef IMAGERATIOTYPES_H
#define IMAGERATIOTYPES_H

#include <QObject>

class ImageRatioTypes : public QObject
{
    Q_OBJECT
public:
    enum class ImageRatioTypesEnum:unsigned int{
        Free = 0,
        Ratio1_1 = 1,
        Ratio16_9 = 2,
        Ratio9_16 = 3,
        Ratio4_3 = 4,
        Ratio3_4 = 5,
        Ratio3_2 = 6,
        Ratio2_3 = 7,
    };
    Q_ENUM(ImageRatioTypesEnum)
};

#endif // IMAGERATIOTYPES_H
