#pragma once

#include <abnf2spirit/mime.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace simdjson {
	template<
			typename value_type,
			glm::length_t length,
			glm::qualifier qualifier>
	auto tag_invoke(
			deserialize_tag,
			value_type& in,
			glm::vec<length, float, qualifier>& out) {

		ondemand::array array{};
		if(auto error = in.get_array().get(array)) return error;

		glm::length_t i = 0;
		for(auto element : array) {
			if(i >= length) return INCORRECT_TYPE;

			double component{};
			if(auto error = element.get_double().get(component)) return error;

			out[i++] = static_cast<float>(component);
		}

		if(i != length) return INCORRECT_TYPE;

		return SUCCESS;
	}

	template<typename value_type>
	auto tag_invoke(deserialize_tag, value_type& in, boost::urls::url& out) {
		std::string_view string{};
		if(auto error = in.get_string().get(string)) return error;

		out = boost::urls::url(string);

		return SUCCESS;
	}

	template<typename value_type>
	auto tag_invoke(deserialize_tag, value_type& in, boost::uuids::uuid& out) {
		std::string_view string{};
		if(auto error = in.get_string().get(string)) return error;

		const auto result = boost::uuids::from_chars(
				string.begin(),
				string.end(),
				out);

		// TODO(Emily): Report malformed UUIDs more clearly.
		if(!result) return INCORRECT_TYPE;

		return SUCCESS;
	}

	template<typename value_type>
	auto tag_invoke(
			deserialize_tag,
			value_type& in,
			abnf2spirit::mime::parsed& out) {

		std::string_view string{};
		if(auto error = in.get_string().get(string)) return error;

		const auto result = abnf2spirit::mime::parse(string);
		if(!result) return INCORRECT_TYPE;

		out = result.value();

		return SUCCESS;
	}
}
