#ifndef TRANSLATION_KIT_H
#define TRANSLATION_KIT_H

/**
 * @brief Translator —— 可复用 CSV 多语言翻译组件
 *
 * umbrella header,业务侧 #include "translation_kit.h" 即可使用全套。
 *
 * 组成:
 *   - Trans                  翻译管理单例(继承 QTranslator)
 *   - CsvTranslationReader   CSV 解析器(独立可测)
 *
 * 典型用法:
 * @code
 *   auto *t = Tool::Trans::getInstance();
 *   t->loadFromDir(appDir + "/../share/translation");
 *   t->setCurrentLangCode("zh_CN");
 *   t->beforeUiReady(engine.rootContext());  // QML 集成
 *   // C++: t->trans("hello")
 *   // QML: qsTr("hello") + trans.transString
 * @endcode
 */

#include "csvtranslationreader.h"
#include "trans.h"

#endif // TRANSLATION_KIT_H
