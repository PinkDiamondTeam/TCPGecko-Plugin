#ifndef BUFFER_CIRCLE_HPP_
#define BUFFER_CIRCLE_HPP_

#include <vector>

class BufferCircle
{
	public:
		//!> Constructor
		BufferCircle();
		//!> Destructor
		~BufferCircle();
		//!> Set circle size
		void Resize(int size);
		//!> Get the circle size
		int Size() { return SoundBuffer.size(); };
		//!> Set/resize the buffer size
		void SetBufferBlockSize(int size);
		//!> Remove a buffer
		void RemoveBuffer(int pos);
		//!> Set all buffers clear
		void ClearBuffer();
		//!> Free all buffers
		void FreeBuffer();
		//!> Switch to next buffer
		void LoadNext();
		//!> Get the current buffer
		unsigned char * GetBuffer() { return GetBuffer(which); };
		//!> Get a buffer at a position
		unsigned char * GetBuffer(int pos) { if(!Valid(pos)) return NULL; else return SoundBuffer[pos]; };
		//!> Get current buffer size
		unsigned int GetBufferSize() { return GetBufferSize(which); };
		//!> Get buffer size at position
		unsigned int GetBufferSize(int pos) { if(!Valid(pos)) return 0; else return BufferSize[pos]; };
		//!> Is current buffer ready
		bool IsBufferReady() { return IsBufferReady(which); };
		//!> Is  a buffer at a position ready
		bool IsBufferReady(int pos) { if(!Valid(pos)) return false; else return BufferReady[pos]; };
		//!> Set a buffer at a position to a ready state
		void SetBufferReady(int pos, bool st);
		//!> Set the buffersize at a position
		void SetBufferSize(int pos, int size);
		//!> Get the current position in the circle
		unsigned short Which() { return which; };

		//!> Get the next location
		inline unsigned short Next() { return (which+1 >= Size()) ? 0 : which+1; }
		inline unsigned short Prev() { if(Size() == 0) return 0; else return ((int)which-1 < 0) ? Size()-1 : which-1; }
	protected:
		//!> Check if the position is a valid position in the vector
		bool Valid(int pos) { return !(pos < 0 || pos >= Size()); };

		unsigned short which;
		unsigned int BufferBlockSize;
		std::vector<unsigned char *> SoundBuffer;
		std::vector<unsigned int> BufferSize;
		std::vector<bool> BufferReady;
};

#endif