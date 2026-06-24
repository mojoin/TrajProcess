/****************************************************************************
** Meta object code from reading C++ file 'ProgressDlg.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../ProgressDlg.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ProgressDlg.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_UIProgress_t {
    QByteArrayData data[8];
    char stringdata0[80];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_UIProgress_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_UIProgress_t qt_meta_stringdata_UIProgress = {
    {
QT_MOC_LITERAL(0, 0, 10), // "UIProgress"
QT_MOC_LITERAL(1, 11, 15), // "positionChanged"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 9), // "nPosition"
QT_MOC_LITERAL(4, 38, 14), // "messageChanged"
QT_MOC_LITERAL(5, 53, 4), // "qMsg"
QT_MOC_LITERAL(6, 58, 12), // "styleChanged"
QT_MOC_LITERAL(7, 71, 8) // "bMarquee"

    },
    "UIProgress\0positionChanged\0\0nPosition\0"
    "messageChanged\0qMsg\0styleChanged\0"
    "bMarquee"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_UIProgress[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   29,    2, 0x06 /* Public */,
       4,    1,   32,    2, 0x06 /* Public */,
       6,    1,   35,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void, QMetaType::QString,    5,
    QMetaType::Void, QMetaType::Bool,    7,

       0        // eod
};

void UIProgress::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        UIProgress *_t = static_cast<UIProgress *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->positionChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->messageChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->styleChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (UIProgress::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&UIProgress::positionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (UIProgress::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&UIProgress::messageChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (UIProgress::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&UIProgress::styleChanged)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject UIProgress::staticMetaObject = { {
    &QObject::staticMetaObject,
    qt_meta_stringdata_UIProgress.data,
    qt_meta_data_UIProgress,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *UIProgress::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *UIProgress::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_UIProgress.stringdata0))
        return static_cast<void*>(this);
    if (!strcmp(_clname, "IProgress"))
        return static_cast< IProgress*>(this);
    return QObject::qt_metacast(_clname);
}

int UIProgress::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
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

// SIGNAL 0
void UIProgress::positionChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void UIProgress::messageChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void UIProgress::styleChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
struct qt_meta_stringdata_ProgressDlg_t {
    QByteArrayData data[9];
    char stringdata0[85];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ProgressDlg_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ProgressDlg_t qt_meta_stringdata_ProgressDlg = {
    {
QT_MOC_LITERAL(0, 0, 11), // "ProgressDlg"
QT_MOC_LITERAL(1, 12, 8), // "SetStyle"
QT_MOC_LITERAL(2, 21, 0), // ""
QT_MOC_LITERAL(3, 22, 8), // "bMarquee"
QT_MOC_LITERAL(4, 31, 4), // "hide"
QT_MOC_LITERAL(5, 36, 4), // "show"
QT_MOC_LITERAL(6, 41, 4), // "exec"
QT_MOC_LITERAL(7, 46, 23), // "slotButtonCancelClicked"
QT_MOC_LITERAL(8, 70, 14) // "slotTimeUpdate"

    },
    "ProgressDlg\0SetStyle\0\0bMarquee\0hide\0"
    "show\0exec\0slotButtonCancelClicked\0"
    "slotTimeUpdate"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ProgressDlg[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    1,   44,    2, 0x0a /* Public */,
       4,    0,   47,    2, 0x0a /* Public */,
       5,    0,   48,    2, 0x0a /* Public */,
       6,    0,   49,    2, 0x0a /* Public */,
       7,    0,   50,    2, 0x08 /* Private */,
       8,    0,   51,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Int,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void ProgressDlg::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ProgressDlg *_t = static_cast<ProgressDlg *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->SetStyle((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->hide(); break;
        case 2: _t->show(); break;
        case 3: { int _r = _t->exec();
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 4: _t->slotButtonCancelClicked(); break;
        case 5: _t->slotTimeUpdate(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject ProgressDlg::staticMetaObject = { {
    &QDialog::staticMetaObject,
    qt_meta_stringdata_ProgressDlg.data,
    qt_meta_data_ProgressDlg,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ProgressDlg::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ProgressDlg::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ProgressDlg.stringdata0))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int ProgressDlg::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 6;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
