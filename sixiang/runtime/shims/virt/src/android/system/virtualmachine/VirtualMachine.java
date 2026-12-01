package android.system.virtualmachine;

import android.os.IBinder;

/**
 * Runtime shim. This GSI ships no com.android.virt APEX, but framework.jar references
 * android.system.virtualmachine.* (SystemServiceRegistry, AiSealManager). The boot
 * class loader must be able to resolve these types.
 */
public final class VirtualMachine {
    public interface VsockConnectionProvider {}

    private VirtualMachine() {}

    public static IBinder binderFromPreconnectedClient(VsockConnectionProvider provider) {
        return null;
    }
}
