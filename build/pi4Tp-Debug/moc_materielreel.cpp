/****************************************************************************
** Meta object code from reading C++ file 'materielreel.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.9)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../materielreel.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'materielreel.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.9. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MaterielReel_t {
    QByteArrayData data[7];
    char stringdata0[62];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MaterielReel_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MaterielReel_t qt_meta_stringdata_MaterielReel = {
    {
QT_MOC_LITERAL(0, 0, 12), // "MaterielReel"
QT_MOC_LITERAL(1, 13, 8), // "deplacer"
QT_MOC_LITERAL(2, 22, 0), // ""
QT_MOC_LITERAL(3, 23, 7), // "vitesse"
QT_MOC_LITERAL(4, 31, 9), // "direction"
QT_MOC_LITERAL(5, 41, 9), // "lireLidar"
QT_MOC_LITERAL(6, 51, 10) // "surveiller"

    },
    "MaterielReel\0deplacer\0\0vitesse\0direction\0"
    "lireLidar\0surveiller"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MaterielReel[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    2,   29,    2, 0x0a /* Public */,
       5,    0,   34,    2, 0x08 /* Private */,
       6,    0,   35,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void, QMetaType::Double, QMetaType::Double,    3,    4,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MaterielReel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MaterielReel *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->deplacer((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 1: _t->lireLidar(); break;
        case 2: _t->surveiller(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MaterielReel::staticMetaObject = { {
    QMetaObject::SuperData::link<Materiel::staticMetaObject>(),
    qt_meta_stringdata_MaterielReel.data,
    qt_meta_data_MaterielReel,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MaterielReel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MaterielReel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MaterielReel.stringdata0))
        return static_cast<void*>(this);
    return Materiel::qt_metacast(_clname);
}

int MaterielReel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = Materiel::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 3;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
