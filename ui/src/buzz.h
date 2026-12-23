#pragma once
// The handheld's vibration motor (a Linux force feedback device), for a light tap under the fingers. Its pulses are
// handed to the kernel once; a tap is then one small write, and the kernel ends it.

namespace banana
{
	class Buzz
	{
	public:
		enum Tap { PICKUP, DROP, TAPS };
		Buzz() = default;
		Buzz(const Buzz&) = delete;
		Buzz& operator=(const Buzz&) = delete;
		~Buzz() { close(); }
		void play(Tap t);	// the first one looks for the motor; without one, nothing

	private:
		bool open();
		void close();
		int fd = -1;
		short ids[TAPS] = { -1, -1 };
	};
}
