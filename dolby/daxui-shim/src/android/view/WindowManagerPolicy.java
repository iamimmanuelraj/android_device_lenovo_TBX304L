package android.view;

/**
 * Shim for the stock Lenovo DaxUI (Android 8.1). Its MainActivity reads
 * WindowManagerPolicy.ACTION_HDMI_PLUGGED by reflection; the class left the
 * framework in Android 9 (now WindowManagerPolicyConstants, hidden), so the
 * app crashed on launch. Shipped as classes2.dex inside DaxUI.apk.
 */
public interface WindowManagerPolicy {
    String ACTION_HDMI_PLUGGED = "android.intent.action.HDMI_PLUGGED";
    String EXTRA_HDMI_PLUGGED_STATE = "state";
}
