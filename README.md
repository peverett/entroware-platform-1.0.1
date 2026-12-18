# Entroware-Platform-1.0.1

If, like me, your Entroware laptop would not boot after upgrading to kernal 
ubuntu-7.0.0.44 (or later), then this was the package that was causing the
problemi, at least for me.

I emailed Entroware... well I think I did. They don't make it easy, and I got
nothing.

So, I vibe-coded the corrections to their package and now I am writing this 
with ubuntu-7.0.0.48 kernal up an running.

## Instructions

1. Backup your existing `/usr/src/entroware-platform-1.0.1` directory.
2. Replace that directories contents with these files.
3. Build the package and hope it works!

```
sudo dkms build -m entroware-platform -v 1.0.1 -k 7.0.0-44-generic
```

If you don't get any errors it should be safe to reboot.

