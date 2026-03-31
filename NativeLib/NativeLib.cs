using System.Runtime.InteropServices;

public static class NativeLib
{
    [UnmanagedCallersOnly(EntryPoint = "Hello")]
    public static int Hello()
    {
        return 42;
    }
}
