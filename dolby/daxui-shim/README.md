DaxUI shim: build classes2.dex and add it to vendor/lenovo/TBX304L/proprietary/vendor/app/DaxUI/DaxUI.apk

    javac -source 8 -target 8 -bootclasspath prebuilts/sdk/30/public/android.jar -d out src/android/view/WindowManagerPolicy.java
    java -cp prebuilts/r8/r8.jar com.android.tools.r8.D8 --min-api 21 --output out out/android/view/WindowManagerPolicy.class
    mv out/classes.dex classes2.dex && zip -0 DaxUI.apk classes2.dex   (the build re-signs the APK)
