package android.system.virtualmachine;

public final class VirtualizationFrameworkInitializer {
    private VirtualizationFrameworkInitializer() {}

    /** No virtualization support in this runtime: services are simply not registered. */
    public static void registerServiceWrappers() {}
}
