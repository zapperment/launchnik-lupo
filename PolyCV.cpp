//**************************************************************************
// PolyCV Reference Implementation: v1.0.1
// Author: Andrew Best (andrew@blamsoft.com)
//
// Copyright (c) 2014 Blamsoft, Inc.
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// See PolyCV.h
//**************************************************************************
#include "PolyCV.h"

// Sender Public
PolyCV_sender_t::PolyCV_sender_t(void) : 
	gate_handshake_phase(0), note_handshake_phase(0) {
	// initialize the lists
	note_list[0].prev = note_list+POLYCV_DATA_LIST_SIZE-1;
	gate_list[0].prev = gate_list+POLYCV_DATA_LIST_SIZE-1;
	for (TJBox_UInt8 i = 0; i < POLYCV_DATA_LIST_SIZE; i++) {
		note_list[i].channel = 0;
		note_list[i].data_val = 0;
		gate_list[i].channel = 0;
		gate_list[i].data_val = 0;
		if (i < POLYCV_DATA_LIST_SIZE-1) {
			note_list[i].next = note_list+i+1;
			gate_list[i].next = gate_list+i+1;
			note_list[i+1].prev = note_list+i;
			gate_list[i+1].prev = gate_list+i;
		}
		else {
			note_list[i].next = note_list;
			gate_list[i].next = gate_list;
		}
	}
	note_list_head = note_list;
	note_list_tail = note_list;
	gate_list_head = gate_list;
	gate_list_tail = gate_list;
	// initialize variables
	current_note_packet.channel1 = 0;
	current_note_packet.data1 = 0;
	current_note_packet.channel2 = 0;
	current_note_packet.data2 = 0;
	current_gate_packet.channel1 = 0;
	current_gate_packet.data1 = 0;
	current_gate_packet.channel2 = 0;
	current_gate_packet.data2 = 0;
}

void PolyCV_sender_t::push_event(TJBox_UInt8 channel, TJBox_UInt8 note, TJBox_UInt8 gate) {
	note_list_head->channel = channel;
	note_list_head->data_val = note;
	note_list_head = note_list_head->next;
	gate_list_head->channel = channel;
	gate_list_head->data_val = gate;
	gate_list_head = gate_list_head->next;
}

void PolyCV_sender_t::push_note_event(TJBox_UInt8 channel, TJBox_UInt8 note) {
	// new note event
	note_list_head->channel = channel;
	note_list_head->data_val = note;
	note_list_head = note_list_head->next;
	// copy existing gate event
	gate_list_head->channel = gate_list_head->prev->channel;
	gate_list_head->data_val = gate_list_head->prev->data_val;
	gate_list_head = gate_list_head->next;
}

void PolyCV_sender_t::push_gate_event(TJBox_UInt8 channel, TJBox_UInt8 gate) {
	// new gate event
	gate_list_head->channel = channel;
	gate_list_head->data_val = gate;
	gate_list_head = gate_list_head->next;
	// copy existing note event
	note_list_head->channel = note_list_head->prev->channel;
	note_list_head->data_val = note_list_head->prev->data_val;
	note_list_head = note_list_head->next;
}

TJBox_Float32 PolyCV_sender_t::pop_polynote_value(void) {
	return pack(pop_note_packet());
}

TJBox_Float32 PolyCV_sender_t::pop_polygate_value(void) {
	return pack(pop_gate_packet());
}

// Sender Private
TJBox_Float32 PolyCV_sender_t::pack(PolyCV_packet_t packet) {
	TJBox_UInt8 channel1 = packet.channel1;
	TJBox_UInt8 data1 = packet.data1;
	TJBox_UInt8 channel2 = packet.channel2;
	TJBox_UInt8 data2 = packet.data2;
	// check limits
	if (channel1 > POLYCV_CHANNEL_MAX) {
		channel1 = POLYCV_CHANNEL_MAX;
	}
	else if (channel1 < POLYCV_CHANNEL_MIN) {
		channel1 = POLYCV_CHANNEL_MIN;
	}
	if (channel2 > POLYCV_CHANNEL_MAX) {
		channel2 = POLYCV_CHANNEL_MAX;
	}
	else if (channel2 < POLYCV_CHANNEL_MIN) {
		channel2 = POLYCV_CHANNEL_MIN;
	}
	if (data1 > POLYCV_DATA_MAX) {
		data1 = POLYCV_DATA_MAX;
	}
	else if (data1 < POLYCV_DATA_MIN) {
		data1 = POLYCV_DATA_MIN;
	}
	if (data2 > POLYCV_DATA_MAX) {
		data2 = POLYCV_DATA_MAX;
	}
	else if (data2 < POLYCV_DATA_MIN) {
		data2 = POLYCV_DATA_MIN;
	}
	// pack the TJBox_Float32
	TJBox_UInt8 num_channels = POLYCV_CHANNEL_MAX - POLYCV_CHANNEL_MIN + 1;
	TJBox_UInt8 num_data = POLYCV_DATA_MAX - POLYCV_DATA_MIN + 1;
	TJBox_Float32 channel1_packed = channel1/(TJBox_Float32)num_channels;
	TJBox_Float32 data1_packed = data1/(TJBox_Float32)num_channels/(TJBox_Float32)num_data;
	TJBox_Float32 channel2_packed = channel2/(TJBox_Float32)num_channels/(TJBox_Float32)num_data/(TJBox_Float32)num_channels;
	TJBox_Float32 data2_packed = data2/(TJBox_Float32)num_channels/(TJBox_Float32)num_data/(TJBox_Float32)num_channels/(TJBox_Float32)num_data;
	TJBox_Float32 all_packed = channel1_packed + data1_packed + channel2_packed + data2_packed;
	// make strictly negative
	all_packed += 1/(TJBox_Float32)num_channels/(TJBox_Float32)num_data/(TJBox_Float32)num_channels/(TJBox_Float32)num_data;
	all_packed *= (TJBox_Float32)-1.0;
	return all_packed;
}

PolyCV_packet_t PolyCV_sender_t::pop_note_packet(void) {
	if (note_list_head == note_list_tail) {
		// idle, send handshake
		if (note_handshake_phase == 0) {
			current_note_packet.channel1 = current_note_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_note_packet.data1 = current_note_packet.data2 = POLYCV_DATA_MAX;
			note_handshake_phase++;
		}
		else if (note_handshake_phase == 1) {
			current_note_packet.channel1 = current_note_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_note_packet.data1 = current_note_packet.data2 = POLYCV_DATA_MIN;
			note_handshake_phase++;
		}
		else if (note_handshake_phase == 2) {
			current_note_packet.channel1 = current_note_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_note_packet.data1 = current_note_packet.data2 = POLYCV_DATA_MAX;
			note_handshake_phase++;
		}
		else if (note_handshake_phase == 3) {
			current_note_packet.channel1 = current_note_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_note_packet.data1 = current_note_packet.data2 = POLYCV_DATA_MIN;
			note_handshake_phase++;
		}
		else {
			current_note_packet.channel1 = current_note_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_note_packet.data1 = current_note_packet.data2 = POLYCV_VERSION;
			note_handshake_phase++;
			if (note_handshake_phase > POLYCV_HANDSHAKE_PERIOD) {
				note_handshake_phase = 0;
			}
		}
		return current_note_packet;
	}
	// new event
	current_note_packet.channel1 = note_list_tail->channel;
	current_note_packet.data1 = note_list_tail->data_val;
	note_list_tail = note_list_tail->next;
	if (note_list_head == note_list_tail) {
		// only 1 new event, repeat the data
		current_note_packet.channel2 = current_note_packet.channel1;
		current_note_packet.data2 = current_note_packet.data1;
		return current_note_packet;
	}
	// second new event
	current_note_packet.channel2 = note_list_tail->channel;
	current_note_packet.data2 = note_list_tail->data_val;
	note_list_tail = note_list_tail->next;
	return current_note_packet;
}

PolyCV_packet_t PolyCV_sender_t::pop_gate_packet(void) {
	if (gate_list_head == gate_list_tail) {
		// idle, send handshake
		if (gate_handshake_phase == 0) {
			current_gate_packet.channel1 = current_gate_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_gate_packet.data1 = current_gate_packet.data2 = POLYCV_DATA_MAX;
			gate_handshake_phase++;
		}
		else if (gate_handshake_phase == 1) {
			current_gate_packet.channel1 = current_gate_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_gate_packet.data1 = current_gate_packet.data2 = POLYCV_DATA_MIN;
			gate_handshake_phase++;
		}
		else if (gate_handshake_phase == 2) {
			current_gate_packet.channel1 = current_gate_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_gate_packet.data1 = current_gate_packet.data2 = POLYCV_DATA_MAX;
			gate_handshake_phase++;
		}
		else if (gate_handshake_phase == 3) {
			current_gate_packet.channel1 = current_gate_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_gate_packet.data1 = current_gate_packet.data2 = POLYCV_DATA_MIN;
			gate_handshake_phase++;
		}
		else {
			current_gate_packet.channel1 = current_gate_packet.channel2 = POLYCV_CHANNEL_MAX;
			current_gate_packet.data1 = current_gate_packet.data2 = POLYCV_VERSION;
			gate_handshake_phase++;
			if (gate_handshake_phase > POLYCV_HANDSHAKE_PERIOD) {
				gate_handshake_phase = 0;
			}
		}
		return current_gate_packet;
	}
	// new event
	current_gate_packet.channel1 = gate_list_tail->channel;
	current_gate_packet.data1 = gate_list_tail->data_val;
	gate_list_tail = gate_list_tail->next;
	if (gate_list_head == gate_list_tail) {
		// only 1 new event, repeat the data
		current_gate_packet.channel2 = current_gate_packet.channel1;
		current_gate_packet.data2 = current_gate_packet.data1;
		return current_gate_packet;
	}
	// second new event
	current_gate_packet.channel2 = gate_list_tail->channel;
	current_gate_packet.data2 = gate_list_tail->data_val;
	gate_list_tail = gate_list_tail->next;
	return current_gate_packet;
}

// Receiver Public
PolyCV_receiver_t::PolyCV_receiver_t(void) : 
	gate_handshake_phase(0), note_handshake_phase(0), gate_handshake_version(0), note_handshake_version(0) {
	// initialize variables
	current_note_packet.channel1 = 0;
	current_note_packet.data1 = 0;
	current_note_packet.channel2 = 0;
	current_note_packet.data2 = 0;
	current_gate_packet.channel1 = 0;
	current_gate_packet.data1 = 0;
	current_gate_packet.channel2 = 0;
	current_gate_packet.data2 = 0;
	for (TJBox_UInt8 i = 0; i <= POLYCV_CHANNEL_MAX; i++) {
		current_note[i] = 0;
		current_gate[i] = 0;
	}
	previous_event1.channel = 0;
	previous_event1.note = 0;
	previous_event1.gate = 0;
	previous_event2.channel = 0;
	previous_event2.note = 0;
	previous_event2.gate = 0;
	// initialize the list
	for (TJBox_UInt8 i = 0; i < POLYCV_DATA_LIST_SIZE; i++) {
		event_list[i].e.channel = 0;
		event_list[i].e.note = 0;
		event_list[i].e.gate = 0;
		if (i < POLYCV_DATA_LIST_SIZE-1) {
			event_list[i].next = event_list+i+1;
		}
		else {
			event_list[i].next = event_list;
		}
	}
	event_list_head = event_list;
	event_list_tail = event_list;
}

int PolyCV_receiver_t::note_handshake(TJBox_Float32 polynote_value) {
	if (note_handshake_phase == 5) {
		return note_handshake_version;
	}
	current_note_packet = unpack(polynote_value);
	if (note_handshake_phase == 0) {
		if (current_note_packet.channel1 == POLYCV_CHANNEL_MAX && current_note_packet.data1 == POLYCV_DATA_MAX &&
			current_note_packet.channel2 == POLYCV_CHANNEL_MAX && current_note_packet.data2 == POLYCV_DATA_MAX) {
			note_handshake_phase = 1;
		}
	}
	else if (note_handshake_phase == 1) {
		if (current_note_packet.channel1 == POLYCV_CHANNEL_MAX && current_note_packet.data1 == POLYCV_DATA_MIN &&
			current_note_packet.channel2 == POLYCV_CHANNEL_MAX && current_note_packet.data2 == POLYCV_DATA_MIN) {
			note_handshake_phase = 2;
		}
		else {
			note_handshake_phase = 0;
		}
	}
	else if (note_handshake_phase == 2) {
		if (current_note_packet.channel1 == POLYCV_CHANNEL_MAX && current_note_packet.data1 == POLYCV_DATA_MAX &&
			current_note_packet.channel2 == POLYCV_CHANNEL_MAX && current_note_packet.data2 == POLYCV_DATA_MAX) {
			note_handshake_phase = 3;
		}
		else {
			note_handshake_phase = 0;
		}
	}
	else if (note_handshake_phase == 3) {
		if (current_note_packet.channel1 == POLYCV_CHANNEL_MAX && current_note_packet.data1 == POLYCV_DATA_MIN &&
			current_note_packet.channel2 == POLYCV_CHANNEL_MAX && current_note_packet.data2 == POLYCV_DATA_MIN) {
			note_handshake_phase = 4;
		}
		else {
			note_handshake_phase = 0;
		}
	}
	else if (note_handshake_phase == 4) {
		if (current_note_packet.channel1 == POLYCV_CHANNEL_MAX && current_note_packet.data1 != POLYCV_DATA_MIN && current_note_packet.data1 != POLYCV_DATA_MAX &&
			current_note_packet.channel2 == POLYCV_CHANNEL_MAX && current_note_packet.data2 != POLYCV_DATA_MIN && current_note_packet.data2 != POLYCV_DATA_MAX &&
			current_note_packet.data1 == current_note_packet.data2) {
			note_handshake_phase = 5;
			note_handshake_version = current_note_packet.data1;
			current_note[current_note_packet.channel1] = current_note_packet.data1; 
		}
		else {
			note_handshake_phase = 0;
		}
	}
	if (note_handshake_phase == 5) {
		return note_handshake_version;
	}
	else {
		return 0;
	}
}

int PolyCV_receiver_t::gate_handshake(TJBox_Float32 polygate_value) {
	if (gate_handshake_phase == 5) {
		return gate_handshake_version;
	}
	current_gate_packet = unpack(polygate_value);
	if (gate_handshake_phase == 0) {
		if (current_gate_packet.channel1 == POLYCV_CHANNEL_MAX && current_gate_packet.data1 == POLYCV_DATA_MAX &&
			current_gate_packet.channel2 == POLYCV_CHANNEL_MAX && current_gate_packet.data2 == POLYCV_DATA_MAX) {
			gate_handshake_phase = 1;
		}
	}
	else if (gate_handshake_phase == 1) {
		if (current_gate_packet.channel1 == POLYCV_CHANNEL_MAX && current_gate_packet.data1 == POLYCV_DATA_MIN &&
			current_gate_packet.channel2 == POLYCV_CHANNEL_MAX && current_gate_packet.data2 == POLYCV_DATA_MIN) {
			gate_handshake_phase = 2;
		}
		else {
			gate_handshake_phase = 0;
		}
	}
	else if (gate_handshake_phase == 2) {
		if (current_gate_packet.channel1 == POLYCV_CHANNEL_MAX && current_gate_packet.data1 == POLYCV_DATA_MAX &&
			current_gate_packet.channel2 == POLYCV_CHANNEL_MAX && current_gate_packet.data2 == POLYCV_DATA_MAX) {
			gate_handshake_phase = 3;
		}
		else {
			gate_handshake_phase = 0;
		}
	}
	else if (gate_handshake_phase == 3) {
		if (current_gate_packet.channel1 == POLYCV_CHANNEL_MAX && current_gate_packet.data1 == POLYCV_DATA_MIN &&
			current_gate_packet.channel2 == POLYCV_CHANNEL_MAX && current_gate_packet.data2 == POLYCV_DATA_MIN) {
			gate_handshake_phase = 4;
		}
		else {
			gate_handshake_phase = 0;
		}
	}
	else if (gate_handshake_phase == 4) {
		if (current_gate_packet.channel1 == POLYCV_CHANNEL_MAX && current_gate_packet.data1 != POLYCV_DATA_MIN && current_gate_packet.data1 != POLYCV_DATA_MAX &&
			current_gate_packet.channel2 == POLYCV_CHANNEL_MAX && current_gate_packet.data2 != POLYCV_DATA_MIN && current_gate_packet.data2 != POLYCV_DATA_MAX &&
			current_gate_packet.data1 == current_gate_packet.data2) {
			gate_handshake_phase = 5;
			gate_handshake_version = current_gate_packet.data1;
			current_gate[current_gate_packet.channel1] = current_gate_packet.data1; 
		}
		else {
			gate_handshake_phase = 0;
		}
	}
	if (gate_handshake_phase == 5) {
		return gate_handshake_version;
	}
	else {
		return 0;
	}
}


void PolyCV_receiver_t::reset_gate_handshake(void) {
	gate_handshake_phase = 0;
	for (int i = 0; i <= POLYCV_CHANNEL_MAX; i++) {
		current_gate[i] = 0;
	}
}

void PolyCV_receiver_t::reset_note_handshake(void) {
	note_handshake_phase = 0;
	for (int i = 0; i <= POLYCV_CHANNEL_MAX; i++) {
		current_note[i] = 0;
	}
}

bool PolyCV_receiver_t::pop_event(PolyCV_event_t *new_event) {
	if (event_list_tail == event_list_head) {
		return false;
	}
	new_event->channel = event_list_tail->e.channel;
	new_event->note = event_list_tail->e.note;
	new_event->gate = event_list_tail->e.gate;
	event_list_tail = event_list_tail->next;
	return true;
}

void PolyCV_receiver_t::receive_note_value(TJBox_Float32 polynote_value) {
	current_note_packet = unpack(polynote_value);
	if (current_note_packet.channel1 < POLYCV_CHANNEL_MIN || current_note_packet.channel1 >= POLYCV_CHANNEL_MAX) {
		return;
	}
	// event 1
	if (current_note[current_note_packet.channel1] != current_note_packet.data1) {
		current_note[current_note_packet.channel1] = current_note_packet.data1;
		push_event(new_event(current_note_packet.channel1, current_note[current_note_packet.channel1], current_gate[current_note_packet.channel1]));
	}
	if (current_note[current_note_packet.channel2] != current_note_packet.data2) {
		current_note[current_note_packet.channel2] = current_note_packet.data2;
		push_event(new_event(current_note_packet.channel2, current_note[current_note_packet.channel2], current_gate[current_note_packet.channel2]));
	}
}

void PolyCV_receiver_t::receive_gate_value(TJBox_Float32 polygate_value) {
	current_gate_packet = unpack(polygate_value);
	if (current_gate_packet.channel1 < POLYCV_CHANNEL_MIN || current_gate_packet.channel1 >= POLYCV_CHANNEL_MAX) {
		return;
	}
	// event 1
	if (current_gate[current_gate_packet.channel1] != current_gate_packet.data1) {
		current_gate[current_gate_packet.channel1] = current_gate_packet.data1;
		push_event(new_event(current_gate_packet.channel1, current_note[current_gate_packet.channel1], current_gate[current_gate_packet.channel1]));
	}
	if (current_gate[current_gate_packet.channel2] != current_gate_packet.data2) {
		current_gate[current_gate_packet.channel2] = current_gate_packet.data2;
		push_event(new_event(current_gate_packet.channel2, current_note[current_gate_packet.channel2], current_gate[current_gate_packet.channel2]));
	}
}

void PolyCV_receiver_t::receive_values(TJBox_Float32 polynote_value, TJBox_Float32 polygate_value) {
	current_note_packet = unpack(polynote_value);
	current_gate_packet = unpack(polygate_value);
	if (current_note_packet.channel1 < POLYCV_CHANNEL_MIN || current_note_packet.channel1 >= POLYCV_CHANNEL_MAX) {
		receive_gate_value(polygate_value);
		return;
	}
	if (current_gate_packet.channel2 < POLYCV_CHANNEL_MIN || current_gate_packet.channel2 >= POLYCV_CHANNEL_MAX) {
		receive_note_value(polynote_value);
		return;
	}
	// event 1
	if (current_note[current_note_packet.channel1] != current_note_packet.data1) {
		current_note[current_note_packet.channel1] = current_note_packet.data1;
		// note change
		if (current_gate_packet.channel1 == current_note_packet.channel1) {
			// gate and note on same channel
			current_gate[current_gate_packet.channel1] = current_gate_packet.data1;
		}
		push_event(new_event(current_note_packet.channel1, current_note[current_note_packet.channel1], current_gate[current_note_packet.channel1]));
	}
	if (current_gate[current_gate_packet.channel1] != current_gate_packet.data1) {
		current_gate[current_gate_packet.channel1] = current_gate_packet.data1;
		// gate change
		if (current_gate_packet.channel1 == current_note_packet.channel1) {
			// gate and note on same channel
			current_note[current_note_packet.channel1] = current_note_packet.data1;
		}
		push_event(new_event(current_gate_packet.channel1, current_note[current_gate_packet.channel1], current_gate[current_gate_packet.channel1]));
	}
	// event 2
	if (current_note[current_note_packet.channel2] != current_note_packet.data2) {
		current_note[current_note_packet.channel2] = current_note_packet.data2;
		// note change
		if (current_gate_packet.channel2 == current_note_packet.channel2) {
			// gate also changed
			current_gate[current_gate_packet.channel2] = current_gate_packet.data2;
		}
		push_event(new_event(current_note_packet.channel2, current_note[current_note_packet.channel2], current_gate[current_note_packet.channel2]));
	}
	if (current_gate[current_gate_packet.channel2] != current_gate_packet.data2) {
		current_gate[current_gate_packet.channel2] = current_gate_packet.data2;
		// gate change
		if (current_gate_packet.channel2 == current_note_packet.channel2) {
			// gate and note on same channel
			current_note[current_note_packet.channel2] = current_note_packet.data2;
		}
		push_event(new_event(current_gate_packet.channel2, current_note[current_gate_packet.channel2], current_gate[current_gate_packet.channel2]));
	}
	previous_polynote_value = polynote_value;
	previous_polygate_value = polygate_value;
}

// Receiver Private
PolyCV_event_t PolyCV_receiver_t::new_event(TJBox_UInt8 channel, TJBox_UInt8 note, TJBox_UInt8 gate) {
	PolyCV_event_t e = {channel, note, gate};
	return e;
}

void PolyCV_receiver_t::push_event(PolyCV_event_t new_event) {
	event_list_head->e.channel = new_event.channel;
	event_list_head->e.note = new_event.note;
	event_list_head->e.gate = new_event.gate;
	event_list_head = event_list_head->next;
}

PolyCV_packet_t PolyCV_receiver_t::unpack(TJBox_Float32 all_packed) {
	PolyCV_packet_t packet = {POLYCV_CHANNEL_MAX, POLYCV_DATA_MAX, POLYCV_CHANNEL_MAX, POLYCV_DATA_MAX};
	if (all_packed >= 0.0 || all_packed < -1.0) {
		return packet;
	}
	// unpack the packet
	TJBox_UInt8 num_channels = POLYCV_CHANNEL_MAX - POLYCV_CHANNEL_MIN + 1;
	TJBox_UInt8 num_data = POLYCV_DATA_MAX - POLYCV_DATA_MIN + 1;
	all_packed *= (TJBox_Float32)-1.0;
	all_packed -= 1/(TJBox_Float32)num_channels/(TJBox_Float32)num_data/(TJBox_Float32)num_channels/(TJBox_Float32)num_data;
	TJBox_UInt8 channel1_out = (TJBox_UInt8)(all_packed*(TJBox_Float32)num_channels);
	TJBox_UInt8 data1_out = (TJBox_UInt8)((all_packed - channel1_out/(TJBox_Float32)num_channels)*(TJBox_Float32)num_data*(TJBox_Float32)num_channels);
	TJBox_UInt8 channel2_out = (TJBox_UInt8)((all_packed - channel1_out/(TJBox_Float32)num_channels - data1_out/(TJBox_Float32)num_channels/(TJBox_Float32)num_data)*(TJBox_Float32)num_channels*(TJBox_Float32)num_data*(TJBox_Float32)num_channels);
	TJBox_UInt8 data2_out = (TJBox_UInt8)((all_packed - channel1_out/(TJBox_Float32)num_channels - data1_out/(TJBox_Float32)num_channels/(TJBox_Float32)num_data - channel2_out/(TJBox_Float32)num_channels/(TJBox_Float32)num_data/(TJBox_Float32)num_channels)*(TJBox_Float32)num_data*(TJBox_Float32)num_channels*(TJBox_Float32)num_data*(TJBox_Float32)num_channels);
	packet.channel1 = channel1_out;
	packet.data1 = data1_out;
	packet.channel2 = channel2_out;
	packet.data2 = data2_out;
	return packet;
}

