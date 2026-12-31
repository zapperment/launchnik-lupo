//**************************************************************************
// PolyCV Reference Implementation: v1.0.1
// Author: Andrew Best (andrew@blamsoft.com)
//
// Copyright (c) 2014 Blamsoft, Inc.
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// See the public function comments.
//**************************************************************************
#include "JukeboxTypes.h"

#define POLYCV_VERSION 1
#define POLYCV_CHANNEL_MAX 15
#define POLYCV_CHANNEL_MIN 0
#define POLYCV_DATA_MAX 127
#define POLYCV_DATA_MIN 0
#define POLYCV_DATA_LIST_SIZE 100
#define POLYCV_HANDSHAKE_PERIOD 200

typedef struct PolyCV_data_node {
	TJBox_UInt8 channel;
	TJBox_UInt8 data_val;
	struct PolyCV_data_node *next;
	struct PolyCV_data_node *prev;
} PolyCV_data_node_t;

typedef struct PolyCV_packet {
	TJBox_UInt8 channel1;
	TJBox_UInt8 data1;
	TJBox_UInt8 channel2;
	TJBox_UInt8 data2;
} PolyCV_packet_t;

typedef struct PolyCV_event {
	TJBox_UInt8 channel;
	TJBox_UInt8 note;
	TJBox_UInt8 gate;
} PolyCV_event_t;

typedef struct PolyCV_event_node {
	PolyCV_event_t e;
	struct PolyCV_event_node *next;
} PolyCV_event_node_t;

class PolyCV_sender_t {
private:
	// variables
	TJBox_UInt32 gate_handshake_phase;
	TJBox_UInt32 note_handshake_phase;
	PolyCV_data_node_t *note_list_head;
	PolyCV_data_node_t *gate_list_head;
	PolyCV_data_node_t *note_list_tail;
	PolyCV_data_node_t *gate_list_tail;
	PolyCV_data_node_t note_list[POLYCV_DATA_LIST_SIZE];
	PolyCV_data_node_t gate_list[POLYCV_DATA_LIST_SIZE];
	PolyCV_packet_t current_note_packet;
	PolyCV_packet_t current_gate_packet;
	// functions
	TJBox_Float32 pack(PolyCV_packet_t packet);
	PolyCV_packet_t pop_note_packet(void);
	PolyCV_packet_t pop_gate_packet(void);
public:
	//**************************************************************************
	// PolyCV_sender_t(void)
	//
	// Create a new Polyphonic CV sender
	//**************************************************************************
	PolyCV_sender_t(void);

	//**************************************************************************
	// void push_event(TJBox_UInt8 channel, TJBox_UInt8 note, TJBox_UInt8 gate)
	//
	// Queues a note on or note off event to be sent
	//**************************************************************************
	void push_event(TJBox_UInt8 channel, TJBox_UInt8 note, TJBox_UInt8 gate);

	//**************************************************************************
	// void push_note_event(TJBox_UInt8 channel, TJBox_UInt8 note)
	//
	// Queues a note change event to be sent
	//**************************************************************************
	void push_note_event(TJBox_UInt8 channel, TJBox_UInt8 note);

	//**************************************************************************
	// void push_gate_event(TJBox_UInt8 channel, TJBox_UInt8 gate)
	//
	// Queues a gate change event to be sent
	//**************************************************************************
	void push_gate_event(TJBox_UInt8 channel, TJBox_UInt8 gate);

	//**************************************************************************
	// TJBox_Float32 pop_polynote_value(void)
	//
	// Gets the value for setting the Polynote CV output
	// This should be called once per batch
	//**************************************************************************
	TJBox_Float32 pop_polynote_value(void);

	//**************************************************************************
	// TJBox_Float32 pop_polygate_value(void)
	//
	// Gets the value for setting the Polygate CV output
	// This should be called once per batch
	//**************************************************************************
	TJBox_Float32 pop_polygate_value(void);
};

class PolyCV_receiver_t {
private:
	// variables
	TJBox_UInt8 gate_handshake_phase;
	TJBox_UInt8 note_handshake_phase;
	TJBox_UInt8 gate_handshake_version;
	TJBox_UInt8 note_handshake_version;
	PolyCV_event_node *event_list_head;
	PolyCV_event_node *event_list_tail;
	PolyCV_event_node event_list[POLYCV_DATA_LIST_SIZE];
	PolyCV_event_t previous_event1;
	PolyCV_event_t previous_event2;
	PolyCV_packet_t current_note_packet;
	PolyCV_packet_t current_gate_packet;
	TJBox_Float32 previous_polynote_value;
	TJBox_Float32 previous_polygate_value;
	TJBox_UInt8 current_note[POLYCV_CHANNEL_MAX+1];
	TJBox_UInt8 current_gate[POLYCV_CHANNEL_MAX+1];
	// functions
	PolyCV_packet_t unpack(TJBox_Float32 all_packed);
	PolyCV_event_t new_event(TJBox_UInt8 channel, TJBox_UInt8 note, TJBox_UInt8 gate);
	void push_event(PolyCV_event_t e);
public:
	//**************************************************************************
	// PolyCV_receiver_t(void (*event_function)(TJBox_UInt8, TJBox_UInt8, TJBox_UInt8))
	//
	// Create a new Polyphonic CV receiver
	//**************************************************************************
	PolyCV_receiver_t(void);

	//**************************************************************************
	// bool gate_handshake(TJBox_Float32 polygate_value)
	//
	// Checks for a handshake. Returns the sender version after the handshake has been received
	//**************************************************************************
	int gate_handshake(TJBox_Float32 polygate_value);

	//**************************************************************************
	// bool note_handshake(TJBox_Float32 polynote_value);
	//
	// Checks for a handshake. Returns the sender version after the handshake has been received
	//**************************************************************************
	int note_handshake(TJBox_Float32 polynote_value);

	//**************************************************************************
	// void reset_gate_handshake(void)
	//
	// Resets the gate handshake status so it must be received again
	//**************************************************************************
	void reset_gate_handshake(void);
	
	//**************************************************************************
	// void reset_note_handshake(void)
	//
	// Resets the note handshake status so it must be received again
	//**************************************************************************
	void reset_note_handshake(void);

	//**************************************************************************
	// void receive_values(TJBox_Float32 polynote_value, TJBox_Float32 polygate_value)
	//
	// Processes the Polynote and Polygate CV values
	// This should be called once per batch
	//**************************************************************************
	void receive_values(TJBox_Float32 polynote_value, TJBox_Float32 polygate_value);

	//**************************************************************************
	// void receive_note_value(TJBox_Float32 polynote_value);
	//
	// Processes the Polynote value when Polygate is not plugged in
	// This should be called once per batch
	//**************************************************************************
	void receive_note_value(TJBox_Float32 polynote_value);

	//**************************************************************************
	// void receive_note_value(TJBox_Float32 polynote_value);
	//
	// Processes the Polygate value when Polynote is not plugged in
	// This should be called once per batch
	//**************************************************************************
	void receive_gate_value(TJBox_Float32 polygate_value);

	//**************************************************************************
	// void pop_event(PolyCV_event_t *new_event)
	//
	// Retrieves a new event discovered by receive_values
	// This should be called until it returns false
	//**************************************************************************
	bool pop_event(PolyCV_event_t *new_event);
};