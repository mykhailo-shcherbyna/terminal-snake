#ifndef TERMINAL_H
#define TERMINAL_H

#include <system_error>
#include <optional>
#include <cstddef>
#include <cerrno>
#include <cstdio>
#include <thread>
#include <atomic>
#include <mutex>
#include <queue>

#include <termios.h>
#include <unistd.h>

// TIO stands for Terminal Input/Output
namespace tio
{
class Listener
{
private:
    // Ctrl+C. With ISIG turned off (see Settings) it arrives as a normal key instead of killing the program.
    static constexpr char interruptKey = '\x03';

    // A held key repeats about 30 times a second, faster than the game uses keys.
    // Capping the queue keeps old keys from piling up and delaying new ones.
    static constexpr std::size_t maxQueuedKeys = 3;

    std::thread mThread{};
    std::mutex mMutex{};

    std::atomic<bool> mListening{false};
    std::atomic<bool> mInterrupted{false};
    std::queue<char> mKeys{};

    // Standalone RAII struct for managing terminal input modes.
    struct Settings
    {
        struct termios original, modified;

        void initializeOriginal()
        {
            // tcgetattr() function fetches the current configuration of the terminal and saves it into a variable.
            // STDIN_FILENO stands for Standard Input File Descriptor and tells tcgetattr to read the settings of the keyboard terminal.
            int status = tcgetattr(STDIN_FILENO, &original);
            if (status == 0) return;

            throw std::system_error(errno, std::generic_category(), "tcgetattr() failed to get terminal attributes");
        }

        void initializeModified()
        {
            modified = original;

            // c_lflag field (Control Local Flags) is an integer inside the termios structure.
            // Terminal uses this integer to store multiple configuration settings at once.
            // Every single bit (1 or 0) inside this integer acts as an on/off toggle for a different terminal feature.

            // ICANON, ECHO and ISIG are integer constants defined in <termios.h>.
            // Each constant has exactly one bit set to 1, representing its specific feature.
            // ICANON: Controls Canonical Mode (waiting for the Enter key).
            // ECHO: Controls Local Echo (printing the keystroke to the screen).
            // ISIG: Controls Signals (Ctrl+C kills the program, Ctrl+Z suspends it).
            //       A killed program never restores these settings, so the keys are handled by the game instead.

            // To turn features off, we combine them using bitwise OR and flip their bits with NOT.
            modified.c_lflag &= ~(ICANON | ECHO | ISIG);

            // c_cc stands for Control Characters array that handles special terminal behaviors.
            // When ICANON (Canonical Mode) is turned off, the array indices VMIN and VTIME are used to configure timeout rules for the read() function.

            // VMIN = 0 means "Do not wait for a minimum number of characters"
            // VTIME = 1 means "Timeout after 0.1 seconds if no key is pressed"
            modified.c_cc[VMIN] = 0;
            modified.c_cc[VTIME] = 1;

            // tcsetattr() takes the terminal configuration we modified in memory and applies it to the terminal.
            // TCSANOW commands the system to apply the changes immediately.
            int status = tcsetattr(STDIN_FILENO, TCSANOW, &modified);
            if (status == 0) return;

            throw std::system_error(errno, std::generic_category(), "tcsetattr() failed to set terminal attributes");
        }

        void restoreOriginal()
        {
            // Automatically restore original settings on destruction
            tcsetattr(STDIN_FILENO, TCSANOW, &original);
        }

        Settings()
        {
            initializeOriginal();
            initializeModified();
        }

        ~Settings()
        {
            restoreOriginal();
        }

        // A copy would restore the terminal a second time
        Settings(const Settings&) = delete;
        Settings& operator=(const Settings&) = delete;
    };

    // Raw terminal mode is active while this holds a value
    std::optional<Settings> mSettings{};

    void listen()
    {
        while (mListening)
        {
            char key = 0;

            // read() is used instead of getchar() because it respects VMIN and VTIME.
            // It returns a number > 0 if a key was read, or 0 if it timed out.
            if (read(STDIN_FILENO, &key, 1) > 0)
            {
                // Instantly delete anything else waiting in the input buffer
                tcflush(STDIN_FILENO, TCIFLUSH);

                // Ctrl+C gets its own flag, so it can't be lost when the queue is full
                if (key == interruptKey)
                {
                    mInterrupted = true;
                    continue;
                }

                // Store the key safely so the main thread can grab it.
                std::lock_guard<std::mutex> lock(mMutex);

                // Skip auto-repeats of a held key, they never change anything
                bool repeated = !mKeys.empty() && mKeys.back() == key;
                if (!repeated && mKeys.size() < maxQueuedKeys)
                {
                    mKeys.push(key);
                }
            }
        }
    }

public:
    Listener() = default;

    // The destructor guarantees the background thread is cleanly stopped if the Listener object is destroyed.
    ~Listener()
    {
        stop();
    }

    // Prevent copying to protect thread safety and terminal state
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;
    Listener(Listener&&) = delete;
    Listener& operator=(Listener&&) = delete;

    void start()
    {
        if (mListening) return;

        // Activate raw terminal mode on the calling thread, before the listen thread starts.
        // If it fails (for example when input is not a terminal), the exception reaches the caller,
        // and nothing gets drawn while the terminal still echoes keys.
        mSettings.emplace();

        mListening = true;

        // Link the thread to the listen loop.
        mThread = std::thread(&Listener::listen, this);
    }

    void stop()
    {
        if (!mListening) return;
        mListening = false;

        if (mThread.joinable())
        {
            mThread.join();
        }

        // Restore the original terminal settings
        mSettings.reset();
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mKeys = {};
    }

    // Public method so the main thread can securely pull keys from the queue without data races.
    char key()
    {
        std::lock_guard<std::mutex> lock(mMutex);

        if (mKeys.empty()) return 0;

        char k = mKeys.front();
        mKeys.pop();
        return k;
    }

    // True once the user pressed Ctrl+C
    bool interrupted() const
    {
        return mInterrupted;
    }
};

// RAII struct that prepares the screen for drawing frames: clears it and hides the cursor.
// The destructor shows the cursor again.
struct Screen
{
    Screen()
    {
        // \033[2J clears the screen, \033[?25l hides the cursor
        std::fputs("\033[2J\033[?25l", stdout);
        std::fflush(stdout);
    }

    ~Screen()
    {
        // \033[?25h shows the cursor
        std::fputs("\033[?25h", stdout);
        std::fflush(stdout);
    }

    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;
};
}

#endif // TERMINAL_H
