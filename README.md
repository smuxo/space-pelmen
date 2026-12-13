# SPACEPELMEN · 0.0.1

Орбитальная история о последней целой копии аварийного каталога. Unreal Engine 5.9, C++, Android ARM64.

[Проверки и сборка](../../actions/workflows/android.yml) · [Инструкция](README.txt)

При изменении main запускаются тесты игровой логики и автономная проверка HLSL. Это не компиляция Unreal Engine.

Для APK нужен отдельный изолированный Linux x64 runner с меткой ue59-android, установленными UE 5.9 и Android SDK/NDK, переменными UE_ROOT и ANDROID_HOME. На вкладке Actions владелец выбирает SpacePelmen → Run workflow → main → Build Android APK. Без подключённого runner сборка будет ждать. После успеха APK появится в Artifacts. Для публичного проекта используйте одноразовую машину без личных ключей.

В репозитории нет проверенной сборки UE или готового APK. Не коммитьте настройки подписи в DefaultEngine.ini.
