// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only
#include "TransferCases.h"
#include <iostream>
int main() {
	try {
		NoteQu::testTransferCases();
		std::cout << "Transfer tests passed\n";
	} catch (const std::exception &failure) {
		std::cerr << failure.what() << '\n';
		return 1;
	}
}
